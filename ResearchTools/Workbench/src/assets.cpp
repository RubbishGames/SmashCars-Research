#include "assets.hpp"
#include "ascii.hpp"
#include "vehicle_config.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <memory>
#include <stdexcept>

namespace research {
namespace {
using Bytes = std::span<const std::uint8_t>;

void require(bool valid, const char* message)
{
    if (!valid) throw std::runtime_error(message);
}

bool matches(Bytes bytes, std::size_t at, std::string_view marker)
{
    return at <= bytes.size() && marker.size() <= bytes.size() - at &&
        std::equal(marker.begin(), marker.end(), bytes.begin() + static_cast<std::ptrdiff_t>(at),
                   [](char a, std::uint8_t b) { return static_cast<std::uint8_t>(a) == b; });
}

std::uint32_t integer(Bytes bytes, std::size_t at, std::size_t width, ByteOrder order)
{
    require(at <= bytes.size() && width <= bytes.size() - at, "Truncated asset integer");
    std::uint32_t result = 0;
    for (std::size_t i = 0; i < width; ++i) {
        const auto shift = (order == ByteOrder::little ? i : width - i - 1) * 8;
        result |= std::uint32_t(bytes[at + i]) << shift;
    }
    return result;
}

std::string text_at(Bytes bytes, std::size_t at, std::size_t end)
{
    require(at <= end && end <= bytes.size(), "Invalid asset string range");
    auto text = bytes.subspan(at, end - at);
    const auto nul = std::find(text.begin(), text.end(), 0);
    require(nul != text.end(), "Unterminated asset name");
    return {reinterpret_cast<const char*>(text.data()), static_cast<std::size_t>(nul - text.begin())};
}

std::string_view base(std::string_view path)
{
    const auto split = path.find_last_of("/\\");
    return split == path.npos ? path : path.substr(split + 1);
}

std::string_view byte_order(ByteOrder order)
{
    return order == ByteOrder::little ? "little-endian" : "big-endian";
}

void compact_texture_pair(const AssetEnvelope& envelope, std::ostream& out)
{
    auto name = lower_ascii(envelope.name);
    if (name.ends_with(".tex")) out << "Split payload path: " << envelope.name << "_data\n";
}
}

AssetEnvelope read_envelope(Bytes bytes)
{
    require(bytes.size() >= 48, "Truncated asset envelope");
    if (matches(bytes, 0, "\x44\x33\x22\x11")) {
        constexpr auto order = ByteOrder::little;
        // The PC directory size excludes the first eight bytes. Payloads are aligned to four.
        const std::uint64_t end = std::uint64_t(integer(bytes, 4, 4, order)) + 8;
        const auto start = (end + 3u) & ~std::uint64_t(3);
        const auto size = integer(bytes, 48, 4, order);
        require(start >= 52 && start <= bytes.size() && size <= bytes.size() - start, "Invalid PC asset payload span");
        return {AssetEnvelopeKind::pc, order, integer(bytes, 36, 4, order),
                static_cast<std::size_t>(start), size, {}};
    }

    const auto order = matches(bytes, 4, "\x11\x22\x33\x44") ? ByteOrder::big : ByteOrder::little;
    require(integer(bytes, 0, 4, order) == 0x12000004 && integer(bytes, 4, 4, order) == 0x11223344,
            "Unsupported asset envelope");
    const auto end = integer(bytes, 12, 4, order);
    const auto copied_end = integer(bytes, 20, 4, order);
    const std::uint64_t start = (std::uint64_t(end) + 3u) & ~std::uint64_t(3);
    const auto size = integer(bytes, 24, 4, order);
    require(end >= 44 && end == copied_end && start <= bytes.size() && size <= bytes.size() - start,
            "Invalid compact asset payload span");
    // Compact names are length-prefixed. An aligned name can end directly before the payload.
    const auto name_bytes = integer(bytes, 36, 4, order);
    require(name_bytes > 0 && name_bytes <= end - 44,
            "Invalid compact asset name span");
    const auto name = std::string(reinterpret_cast<const char*>(bytes.data() + 44), name_bytes);
    require(name.find('\0') == name.npos, "Unexpected terminator in compact asset name");
    return {AssetEnvelopeKind::compact, order, integer(bytes, 8, 4, order),
            static_cast<std::size_t>(start), size, name};
}

std::vector<std::string> read_pc_scene_names(Bytes bytes)
{
    const auto envelope = read_envelope(bytes);
    require(envelope.kind == AssetEnvelopeKind::pc && envelope.type == 1, "Expected a PC scene envelope");
    const auto end = std::uint64_t(integer(bytes, 4, 4, envelope.order)) + 8;
    auto start = std::uint64_t(integer(bytes, 24, 4, envelope.order)) + 8;
    require(start < end && end <= bytes.size(), "Invalid PC scene name table");
    std::vector<std::string> names;
    while (start < end) {
        auto name = text_at(bytes, static_cast<std::size_t>(start), static_cast<std::size_t>(end));
        start += name.size() + 1;
        if (!name.empty()) names.push_back(std::move(name));
    }
    return names;
}

std::optional<std::string_view> read_ps3_scene_config(Bytes bytes)
{
    const auto envelope = read_envelope(bytes);
    require(envelope.kind == AssetEnvelopeKind::compact && envelope.order == ByteOrder::big &&
            lower_ascii(envelope.name) == "scripts.sbf", "Expected PS3 scripts.sbf");
    const auto payload = bytes.subspan(envelope.payload_offset, envelope.payload_size);
    if (!matches(payload, 0, std::string_view("cfg\0", 4))) return std::nullopt;
    require(payload.size() >= 12 && integer(payload, 4, 4, envelope.order) == 0,
            "Unsupported PS3 cfg record header");
    const auto length = integer(payload, 8, 4, envelope.order);
    require(length <= payload.size() - 12, "Invalid PS3 cfg record length");
    return std::string_view(reinterpret_cast<const char*>(payload.data() + 12), length);
}

TextureInfo read_texture_info(Bytes bytes)
{
    const auto envelope = read_envelope(bytes);
    const auto order = envelope.order;
    if (envelope.kind == AssetEnvelopeKind::pc) {
        const auto footer = envelope.payload_offset + envelope.payload_size + 20;
        require(footer <= bytes.size() && bytes.size() - footer >= 28 && matches(bytes, footer, "vtbl"),
                "PC texture descriptor not found");
        require(bytes[footer + 16] <= 1, "Unsupported PC texture face field");
        const TextureInfo result{integer(bytes, footer + 4, 2, order), integer(bytes, footer + 6, 2, order),
                                 bytes[footer + 17], integer(bytes, footer + 12, 4, order),
                                 bytes[footer + 16] ? 6u : 1u};
        require(result.width && result.height && result.mip_field && result.mip_field <= 16, "Invalid PC texture dimensions");
        return result;
    }
    require(order == ByteOrder::big && lower_ascii(envelope.name).ends_with(".tex"), "Expected PS3 texture metadata");
    const auto payload = bytes.subspan(envelope.payload_offset, envelope.payload_size);
    // Validate the vtbl descriptor rather than presuming a fixed offset after the variable name table.
    for (std::size_t at = 0; at + 28 <= payload.size(); at += 4) {
        if (!matches(payload, at, "vtbl")) continue;
        const TextureInfo result{integer(payload, at + 8, 4, order), integer(payload, at + 12, 4, order),
                                 integer(payload, at + 16, 4, order), integer(payload, at + 24, 4, order), 0};
        if (result.width && result.height && result.width <= 16384 && result.height <= 16384 &&
            result.mip_field && result.mip_field <= 16) return result;
    }
    throw std::runtime_error("PS3 texture descriptor not found");
}

SplitTexture read_split_texture(const ArchiveReader& archive, std::string_view entry)
{
    const auto metadata = archive.read(entry);
    const auto reference = read_envelope(metadata);
    require(reference.kind == AssetEnvelopeKind::compact && reference.order == ByteOrder::big &&
            lower_ascii(reference.name).ends_with(".tex"), "Expected PS3 split texture metadata");
    auto data = archive.read(std::string(entry) + "_data");
    const auto data_envelope = read_envelope(data);
    require(data_envelope.kind == AssetEnvelopeKind::compact && data_envelope.order == reference.order &&
            lower_ascii(data_envelope.name) == lower_ascii(reference.name + "_data"),
            "Split texture metadata and data names disagree");
    return {read_texture_info(metadata), data_envelope, std::move(data)};
}

std::vector<HavokHeader> find_havok_headers(Bytes bytes)
{
    std::vector<HavokHeader> result;
    for (std::size_t at = 0; at + 56 <= bytes.size(); ++at) {
        if (bytes[at] != 0x57 || !matches(bytes, at, "\x57\xe0\xe0\x57\x10\xc0\xc0\x10")) continue;
        const auto width = bytes[at + 16];
        const auto endian = bytes[at + 17];
        if ((width != 4 && width != 8) || endian > 1 || !matches(bytes, at + 40, "Havok-")) continue;
        const auto order = endian ? ByteOrder::little : ByteOrder::big;
        const auto sections = integer(bytes, at + 20, 4, order);
        if (!sections || sections > 64) continue;
        const auto version_bytes = bytes.subspan(at + 40, 16);
        if (std::find(version_bytes.begin(), version_bytes.end(), 0) == version_bytes.end()) continue;
        auto version = text_at(bytes, at + 40, at + 56);
        result.push_back({at, std::move(version), width, order, sections});
    }
    return result;
}

std::vector<HavokSection> read_havok_sections(Bytes bytes, const HavokHeader& header)
{
    require(header.version == "Havok-6.1.0-r1" && header.pointer_width == 4 &&
            header.sections > 0 && header.sections <= 64 &&
            matches(bytes, header.offset, "\x57\xe0\xe0\x57\x10\xc0\xc0\x10"),
            "Unsupported Havok section directory");
    const auto fixed_header = std::size_t(64);
    const auto stride = std::size_t(48);
    const auto header_size = fixed_header + stride * header.sections;
    require(header_size <= bytes.size() - header.offset, "Truncated Havok directory");
    std::vector<HavokSection> result;
    for (std::size_t i = 0; i < header.sections; ++i) {
        const auto cell = header.offset + fixed_header + i * stride;
        const auto start = integer(bytes, cell + 20, 4, header.order);
        HavokSection section{text_at(bytes, cell, cell + 20), header.offset + start,
                             integer(bytes, cell + 24, 4, header.order),
                             integer(bytes, cell + 28, 4, header.order),
                             integer(bytes, cell + 32, 4, header.order),
                             integer(bytes, cell + 36, 4, header.order),
                             integer(bytes, cell + 40, 4, header.order),
                             integer(bytes, cell + 44, 4, header.order)};
        require(start >= header_size && section.data_offset <= bytes.size() &&
                section.end <= bytes.size() - section.data_offset && section.local_fixups <= section.global_fixups &&
                section.global_fixups <= section.virtual_fixups && section.virtual_fixups <= section.exports &&
                section.exports <= section.imports && section.imports <= section.end, "Invalid Havok section bounds");
        result.push_back(std::move(section));
    }
    return result;
}

OggFirstPage read_ogg_first_page(Bytes bytes)
{
    require(bytes.size() >= 27 && matches(bytes, 0, "OggS") && bytes[4] == 0, "Unsupported Ogg header");
    const auto segments = bytes[26];
    const std::size_t body = 27u + segments;
    require(body <= bytes.size(), "Truncated Ogg segment table");
    std::size_t page_size = body;
    std::size_t first_packet = 0;
    bool first_ends = false;
    for (const auto lace : bytes.subspan(27, segments)) {
        page_size += lace;
        if (!first_ends) {
            first_packet += lace;
            first_ends = lace != 255;
        }
    }
    require(page_size <= bytes.size(), "Truncated Ogg page");
    const auto packet = bytes.subspan(body, first_packet);
    OggFirstPage info{integer(bytes, 14, 4, ByteOrder::little), page_size, "unknown", {}, {}};
    if (!(bytes[5] & 1) && first_ends) {
        if (matches(packet, 0, "\x01vorbis")) {
            info.codec = "Vorbis";
            if (packet.size() >= 30) {
                const auto channels = packet[11];
                const auto rate = integer(packet, 12, 4, ByteOrder::little);
                const auto small = packet[28] & 15;
                const auto large = packet[28] >> 4;
                require(integer(packet, 7, 4, ByteOrder::little) == 0 && channels && rate &&
                        small >= 6 && large <= 13 && small <= large && (packet[29] & 1),
                        "Invalid Vorbis identification header");
                info.channels = channels;
                info.sample_rate = rate;
            }
        } else if (matches(packet, 0, "OpusHead")) info.codec = "Opus";
    }
    return info;
}

MsfcHeader read_msfc_header(Bytes prefix, std::uint64_t file_bytes)
{
    constexpr std::size_t header_size = 64;
    constexpr auto order = ByteOrder::big;
    require(prefix.size() >= header_size && matches(prefix, 0, "MSFC"), "Unsupported MSFC header");
    const MsfcHeader header{integer(prefix, 4, 4, order), integer(prefix, 8, 4, order),
                            integer(prefix, 12, 4, order), integer(prefix, 16, 4, order)};
    require(file_bytes >= header_size && header.data_bytes <= file_bytes - header_size, "MSFC data span outside file");
    return header;
}

std::vector<SceneBundle> match_scene_bundles(const ArchiveInventory& scenes, const ArchiveInventory& geometry,
                                             const ArchiveInventory* scripts)
{
    std::vector<SceneBundle> result;
    for (const auto& scene : scenes.resources) {
        const auto name = lower_ascii(std::string(base(scene.name)));
        if (!name.ends_with(".sbf") || name == "scripts.sbf") continue;
        SceneBundle item{};
        item.id = name.substr(0, name.size() - 4);
        item.scene = scene.name;
        const auto geom = item.id + ".geom";
        const auto hashed_suffix = "_" + name + ".geomdata";
        for (const auto& resource : geometry.resources) {
            const auto resource_name = lower_ascii(std::string(base(resource.name)));
            if (resource_name == geom || (resource_name.size() == hashed_suffix.size() + 8 &&
                resource_name.ends_with(hashed_suffix) && resource_name.substr(0, 8).find_first_not_of("0123456789abcdef") == std::string::npos))
                item.geometry.push_back(resource.name);
        }
        const auto match_scripts = [&](const ArchiveInventory& inventory) {
            const auto prefix = "/" + item.id + "/";
            const auto config = "/levels" + prefix + "cfg.lua";
            for (const auto& resource : inventory.resources) {
                const auto path = lower_ascii(resource.name);
                if (path == prefix + "scripts.sbf" || path == config) item.scripts.push_back(resource.name);
            }
        };
        match_scripts(scenes);
        if (scripts) match_scripts(*scripts);
        result.push_back(std::move(item));
    }
    return result;
}

void inspect_asset(std::string_view entry, Bytes bytes, std::ostream& out)
{
    const auto envelope = read_envelope(bytes);
    out << "Envelope: " << (envelope.kind == AssetEnvelopeKind::pc ? "PC" : "compact")
        << ", " << byte_order(envelope.order) << "\nObject type: " << envelope.type
        << "\nPayload offset: " << envelope.payload_offset << "\nPayload bytes: " << envelope.payload_size << '\n';
    if (!envelope.name.empty()) out << "Resource name: " << envelope.name << '\n';
    const auto name = lower_ascii(std::string(entry));
    if (name.ends_with(".tex")) {
        const auto info = read_texture_info(bytes);
        out << "Texture: " << info.width << 'x' << info.height << ", mip field " << info.mip_field
            << ", format code " << info.format_code;
        if (info.faces) out << ", faces " << info.faces;
        out << '\n';
        if (envelope.kind == AssetEnvelopeKind::compact) compact_texture_pair(envelope, out);
    }
    if (name.ends_with(".sbf")) {
        if (envelope.kind == AssetEnvelopeKind::pc && envelope.type == 1) {
            const auto names = read_pc_scene_names(bytes);
            out << "PC scene name records: " << names.size() << '\n';
            for (const auto& reference : names) out << "  " << reference << '\n';
        }
        for (const auto& pack : find_havok_headers(bytes))
            out << "Havok: " << pack.version << " at " << pack.offset << ", " << unsigned(pack.pointer_width)
                << "-byte pointers, " << byte_order(pack.order) << ", " << pack.sections << " sections\n";
    }
}

void inspect_audio(const std::filesystem::path& path, std::ostream& out)
{
    std::ifstream input(path, std::ios::binary);
    require(bool(input), "Could not open audio resource");
    // The largest Ogg page has 255 lacing entries, each describing up to 255 bytes.
    std::vector<std::uint8_t> data(27 + 255 + 255 * 255);
    input.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
    require(!input.bad(), "Could not read audio header");
    data.resize(static_cast<std::size_t>(input.gcount()));
    if (matches(data, 0, "OggS")) {
        const auto page = read_ogg_first_page(data);
        out << "Ogg " << page.codec << ", first page " << page.page_bytes << " bytes, stream " << page.stream_serial << '\n';
        if (page.channels && page.sample_rate)
            out << "Channels: " << unsigned(*page.channels) << "\nSample rate: " << *page.sample_rate << " Hz\n";
    } else if (matches(data, 0, "MSFC")) {
        const auto header = read_msfc_header(data, std::filesystem::file_size(path));
        out << "MSFC, coding field " << header.coding_field << ", channel field " << header.channel_field
            << ", rate field " << header.rate_field << ", data bytes " << header.data_bytes << '\n';
    } else {
        out << "Unrecognized audio container. File bytes: " << std::filesystem::file_size(path) << '\n';
    }
}

void inspect_scene_bundles(const std::filesystem::path& folder, std::ostream& out)
{
    const auto scenes = inventory_archive(folder / "scenes.ga");
    const auto geometry = inventory_archive(folder / "Geometry.ga");
    std::filesystem::path script_path;
    for (const auto* candidate : {"scripts.ga", "scripts.sdat"}) {
        if (std::filesystem::is_regular_file(folder / candidate)) {
            script_path = folder / candidate;
            break;
        }
    }
    std::unique_ptr<ArchiveReader> scripts;
    if (!script_path.empty()) scripts = std::make_unique<ArchiveReader>(script_path);
    for (const auto& bundle : match_scene_bundles(scenes, geometry, scripts ? &scripts->inventory() : nullptr)) {
        out << bundle.id << '\t' << bundle.scene;
        for (const auto& geometry_path : bundle.geometry) out << "\tgeometry:" << geometry_path;
        for (const auto& script : bundle.scripts) out << "\tscript:" << script;
        if (scripts) {
            for (const auto& script : bundle.scripts) {
                const auto is_lua = script.ends_with("/cfg.lua");
                const auto is_ps3 = script_path.extension() == ".sdat" && script.ends_with("/scripts.sbf");
                if (!is_lua && !is_ps3) continue;
                const auto resource = scripts->read(script, 4u * 1024 * 1024);
                const auto config = is_lua
                    ? std::optional(std::string_view(reinterpret_cast<const char*>(resource.data()), resource.size()))
                    : read_ps3_scene_config(resource);
                const auto deps = config ? read_common_dependencies(*config) : std::nullopt;
                if (deps) for (const auto& dep : *deps) out << "\tcommon:" << dep;
            }
        }
        out << '\n';
    }
}
}

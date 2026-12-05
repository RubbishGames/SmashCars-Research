#include "archive.hpp"
#include "ascii.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <map>
#include <span>
#include <stdexcept>
#include <unordered_set>

namespace research {
namespace {

using Bytes = std::vector<std::uint8_t>;
using View = std::span<const std::uint8_t>;

void require(bool valid, const char* error)
{
    if (!valid) throw std::runtime_error(error);
}

std::uint32_t u32(View bytes, std::size_t offset)
{
    require(offset <= bytes.size() && bytes.size() - offset >= 4, "Truncated integer in GA index");
    std::uint32_t value = 0;
    for (unsigned i = 0; i < 4; ++i) value |= std::uint32_t(bytes[offset + i]) << (8 * i);
    return value;
}

bool has_magic(View bytes, std::string_view magic)
{
    return bytes.size() >= magic.size() && std::equal(magic.begin(), magic.end(), bytes.begin(),
        [](char left, std::uint8_t right) { return static_cast<std::uint8_t>(left) == right; });
}

std::string format(View header)
{
    if (has_magic(header, std::string_view("jkGA\x05\0", 6))) {
        if (header.size() >= 12) {
            switch (u32(header, 8)) {
            case 0x00010004: return "jkGA version 5 (PC header tag)";
            case 0x00020004: return "jkGA version 5 (PS3 header tag)";
            }
        }
        return "jkGA version 5 (unclassified header tag)";
    }
    if (has_magic(header, "jkGA")) return "jkGA family (unhandled version or byte order)";
    if (has_magic(header, std::string_view("SCE\0", 4))) return "Sony SCE container (content not decoded)";
    if (has_magic(header, "\x7f" "ELF")) return "ELF image";
    if (has_magic(header, "MZ")) return "DOS MZ header (possible PE image)";
    if (has_magic(header, std::string_view("\0PSF", 4))) return "PlayStation SFO metadata";
    return "Unrecognized header";
}

struct Section {
    std::size_t start;
    std::size_t end;
};

class Directory {
public:
    Directory(View bytes, std::uint64_t file_size, std::uint32_t base, std::uint32_t packet_limit)
        : bytes_(bytes), file_size_(file_size), base_(base), packet_limit_(packet_limit) {}

    std::vector<Resource> read()
    {
        const auto header_size = u32(bytes_, 0);
        require(header_size == 12 || header_size == 16 || header_size == 24, "Unrecognized GA index section table");
        for (std::size_t place = 4; place < header_size; place += 4) {
            const auto start = u32(bytes_, place);
            require(start < bytes_.size() && (sections_.empty() ? start == header_size + 24
                                                               : start > sections_.back().start),
                    "Invalid GA index section bounds");
            if (!sections_.empty()) sections_.back().end = start;
            sections_.push_back({start, bytes_.size()});
        }
        const auto root = sections_.front();
        require(has_magic(bytes_.subspan(root.start, root.end - root.start), std::string_view("jkR\0", 4)),
                "Unrecognized GA root section");
        walk(root.start + 4, root.end, u32(bytes_, header_size + 4), {}, 0);
        return std::move(resources_);
    }
private:
    std::pair<std::size_t,std::size_t> pointer(std::size_t location) const
    {
        const auto packed = u32(bytes_, location);
        const auto section = packed >> 24;
        require(section > 0 && section <= sections_.size(), "Invalid GA pointer section");
        const auto bounds = sections_[section - 1];
        const auto target = bounds.start + (packed & 0x00ffffff);
        require(target < bounds.end && target % 4 == 0, "GA pointer outside its section");
        return {target, bounds.end};
    }

    std::string name(std::size_t location) const
    {
        const auto [place, end] = pointer(location);
        auto value = bytes_.subspan(place, end - place);
        auto nul = std::find(value.begin(), value.end(), 0);
        require(nul != value.end() && nul != value.begin(), "Invalid GA name");
        return {reinterpret_cast<const char*>(value.data()), static_cast<std::size_t>(nul - value.begin())};
    }

    void walk(std::size_t place, std::size_t limit, std::uint32_t count, const std::string& prefix, unsigned depth)
    {
        require(depth <= 64 && count > 0 && count <= 100000 && place <= limit &&
                    count <= (limit - place) / 24, "Invalid GA descriptor span");
        for (std::uint32_t entry = 0; entry < count; ++entry, place += 24) {
            require(seen_.size() < 200000 && seen_.insert(place).second, "GA descriptor cycle or limit");
            const auto path = prefix + "/" + name(place);
            const auto children = u32(bytes_, place + 4);
            const auto child_pointer = u32(bytes_, place + 8);
            const auto packets = u32(bytes_, place + 12);
            const auto packet_pointer = u32(bytes_, place + 16);
            require(u32(bytes_, place + 20) == 0, "Unrecognized GA descriptor");
            if (children) {
                require(!packets && !packet_pointer, "Mixed GA descriptor");
                const auto [next, end] = pointer(place + 8);
                walk(next, end, children, path, depth + 1);
            } else {
                require(!child_pointer && packets, "Invalid GA file descriptor");
                const auto [next, end] = pointer(place + 16);
                resources_.push_back(resource(path, next, end, packets));
            }
        }
    }

    Resource resource(const std::string& path, std::size_t place, std::size_t limit, std::uint32_t count) const
    {
        require(count <= (limit - place) / 12, "Invalid GA packet span");
        Resource result{};
        result.name = path;
        std::uint32_t previous_offset = 0;
        for (std::uint32_t packet = 0; packet + 1 < count; ++packet, place += 12) {
            const auto packed = u32(bytes_, place);
            const auto length = packed & 0x0fffffff;
            const auto kind = packed >> 28;
            const auto decoded_offset = u32(bytes_, place + 4);
            const auto stored_offset = u32(bytes_, place + 8);
            require(kind <= 2 && length > 0 && length <= packet_limit_ &&
                    (packet ? decoded_offset > previous_offset : decoded_offset == 0) &&
                    std::uint64_t(base_) + stored_offset + length <= file_size_, "Invalid GA packet");
            previous_offset = decoded_offset;
            result.packets.push_back({stored_offset, length, decoded_offset, kind});
            switch (kind) {
            case 0: ++result.raw_packets; break;
            case 1: ++result.rle_packets; break;
            case 2: ++result.lz_packets; break;
            }
        }
        result.decoded_size = u32(bytes_, place + 4);
        require(u32(bytes_, place) == 0x40000000 && u32(bytes_, place + 8) == 0xffffffff &&
                    (count == 1 ? result.decoded_size == 0 : result.decoded_size > previous_offset),
                "Invalid GA packet terminator");
        return result;
    }

    View bytes_;
    std::uint64_t file_size_;
    std::uint32_t base_, packet_limit_;
    std::vector<Section> sections_;
    std::unordered_set<std::size_t> seen_;
    std::vector<Resource> resources_;
};
}

ArchiveInventory inventory_archive(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    require(bool(stream), "Could not open archive");
    const auto file_size = std::filesystem::file_size(path);
    std::array<std::uint8_t,36> header{};
    stream.read(reinterpret_cast<char*>(header.data()), header.size());
    require(bool(stream) && has_magic(header, std::string_view("jkGA\x05\0", 6)), "Expected a jkGA v5 header");
    const auto length = u32(header, 24);
    const auto base = u32(header, 28);
    require(length > 0 && length <= 32u * 1024 * 1024 && 36ull + length <= base && base <= file_size,
            "Invalid GA directory bounds");
    Bytes bytes(length);
    stream.read(reinterpret_cast<char*>(bytes.data()), length);
    require(bool(stream), "Could not read GA directory");
    auto seed = length;
    for (auto& byte : bytes) {
        seed = seed * 1664525u + 1013904223u;
        byte ^= static_cast<std::uint8_t>(seed + (seed >> 8) + (seed >> 16));
    }
    return {length, base, Directory(bytes, file_size, base, u32(header, 32)).read()};
}

ArchiveReader::ArchiveReader(std::filesystem::path path)
    : path_(std::move(path)), inventory_(inventory_archive(path_)) {}

std::vector<std::uint8_t> ArchiveReader::read(std::string_view name, std::size_t output_limit) const
{
    auto key = lower_ascii(std::string(name));
    std::replace(key.begin(), key.end(), '\\', '/');
    if (!key.starts_with('/')) key.insert(key.begin(), '/');
    const Resource* entry = nullptr;
    for (const auto& resource : inventory_.resources) {
        if (lower_ascii(resource.name) != key) continue;
        require(!entry, "Archive path is ambiguous");
        entry = &resource;
    }
    require(entry, "Resource path not found in archive");
    require(entry->decoded_size <= output_limit, "Resource exceeds caller's output limit");

    std::ifstream input(path_, std::ios::binary);
    require(bool(input), "Could not reopen archive");
    Bytes output;
    output.reserve(entry->decoded_size);
    for (std::size_t i = 0; i < entry->packets.size(); ++i) {
        const auto& packet = entry->packets[i];
        const auto finish = i + 1 < entry->packets.size()
            ? entry->packets[i + 1].decoded_offset : entry->decoded_size;
        require(output.size() == packet.decoded_offset, "Unexpected packet boundary");
        require(packet.stored_size <= output_limit, "Stored packet exceeds caller's limit");
        Bytes stored(packet.stored_size);
        input.seekg(static_cast<std::streamoff>(std::uint64_t(inventory_.payload_base) + packet.stored_offset));
        input.read(reinterpret_cast<char*>(stored.data()), packet.stored_size);
        require(bool(input), "Truncated stored packet");
        if (packet.encoding == 0) {
            require(stored.size() == finish - output.size(), "Raw packet size mismatch");
            output.insert(output.end(), stored.begin(), stored.end());
            continue;
        }
        std::size_t cursor = 0;
        const auto next = [&] {
            require(cursor < stored.size(), "Truncated compressed packet");
            return stored[cursor++];
        };
        const auto number = [&] {
            std::uint32_t value = 0;
            for (unsigned n = 0; n < 4; ++n) {
                const auto byte = next();
                value = (value << 7) | (byte & 0x7fu);
                if (!(byte & 0x80u)) return value;
            }
            throw std::runtime_error("Oversized back-reference integer");
        };
        const auto marker = packet.encoding == 2 ? next() : std::uint8_t(0);
        while (cursor < stored.size()) {
            const auto byte = next();
            if (packet.encoding == 1 && byte >= 0xc1) {
                const auto count = std::size_t(byte - 0xc0);
                const auto value = next();
                require(count <= finish - output.size(), "RLE packet expands beyond declaration");
                output.insert(output.end(), count, value);
            } else if (packet.encoding == 2 && byte == marker) {
                const auto count = number();
                if (!count) {
                    require(output.size() < finish, "LZ packet expands beyond declaration");
                    output.push_back(marker);
                    continue;
                }
                const auto distance = number();
                require(distance && distance <= output.size() - packet.decoded_offset &&
                        count <= finish - output.size(), "Invalid LZ back-reference");
                for (std::uint32_t j = 0; j < count; ++j) output.push_back(output[output.size() - distance]);
            } else {
                require(output.size() < finish, "Compressed packet expands beyond declaration");
                output.push_back(byte);
            }
        }
        require(output.size() == finish, "Decoded packet size mismatch");
    }
    return output;
}

void inspect_resource(const std::filesystem::path& path, std::string_view filter, std::ostream& out)
{
    std::ifstream stream(path, std::ios::binary);
    require(bool(stream), "Could not open resource");
    std::array<std::uint8_t,12> header{};
    stream.read(reinterpret_cast<char*>(header.data()), header.size());
    const auto bytes = View(header).first(static_cast<std::size_t>(stream.gcount()));
    out << "Format: " << format(bytes) << "\nFile bytes: " << std::filesystem::file_size(path) << '\n';
    if (!has_magic(bytes, std::string_view("jkGA\x05\0", 6))) return;
    const auto archive = inventory_archive(path);
    out << "Directory bytes: " << archive.index_bytes << "\nPayload offset: " << archive.payload_base
        << "\nEntries: " << archive.resources.size() << "\n";
    std::map<std::string, std::size_t> extensions;
    std::uint64_t total = 0;
    for (const auto& resource : archive.resources) {
        const auto extension = lower_ascii(std::filesystem::path(resource.name).extension().string());
        ++extensions[extension.empty() ? "[none]" : extension];
        total += resource.decoded_size;
    }
    out << "Declared decoded bytes: " << total << "\nEntries by extension\n";
    for (const auto& [extension, count] : extensions) out << extension << '\t' << count << '\n';
    if (filter.empty()) return;
    const auto needle = lower_ascii(std::string(filter));
    out << "\nMatching paths (declared bytes, raw/RLE/LZ packet counts)\n";
    std::size_t found = 0;
    for (const auto& resource : archive.resources) {
        if (lower_ascii(resource.name).find(needle) == std::string::npos) continue;
        if (++found > 100) continue;
        out << resource.name << '\t' << resource.decoded_size << '\t' << resource.raw_packets << '/'
            << resource.rle_packets << '/' << resource.lz_packets << '\n';
    }
    if (!found) out << "None recorded.\n";
    if (found > 100) out << "Showing 100 of " << found << " matches.\n";
}
}

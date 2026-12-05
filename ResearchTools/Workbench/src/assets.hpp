#pragma once

#include "archive.hpp"

#include <span>
#include <optional>

namespace research {

enum class ByteOrder { little, big };
enum class AssetEnvelopeKind { pc, compact };

struct AssetEnvelope {
    AssetEnvelopeKind kind;
    ByteOrder order;
    std::uint32_t type;
    std::size_t payload_offset;
    std::size_t payload_size;
    std::string name;
};

struct TextureInfo {
    std::uint32_t width;
    std::uint32_t height;
    std::uint32_t mip_field;
    std::uint32_t format_code;
    std::uint32_t faces;
};

struct SplitTexture {
    TextureInfo info;
    AssetEnvelope data_envelope;
    std::vector<std::uint8_t> data_member;
};

struct HavokHeader {
    std::size_t offset;
    std::string version;
    std::uint8_t pointer_width;
    ByteOrder order;
    std::uint32_t sections;
};

struct HavokSection {
    std::string name;
    std::size_t data_offset;
    std::uint32_t local_fixups;
    std::uint32_t global_fixups;
    std::uint32_t virtual_fixups;
    std::uint32_t exports;
    std::uint32_t imports;
    std::uint32_t end;
};

struct OggFirstPage {
    std::uint32_t stream_serial;
    std::size_t page_bytes;
    std::string codec;
    std::optional<std::uint8_t> channels;
    std::optional<std::uint32_t> sample_rate;
};

struct MsfcHeader {
    std::uint32_t coding_field;
    std::uint32_t channel_field;
    std::uint32_t data_bytes;
    std::uint32_t rate_field;
};

struct SceneBundle {
    std::string id;
    std::string scene;
    std::vector<std::string> geometry;
    std::vector<std::string> scripts;
};

AssetEnvelope read_envelope(std::span<const std::uint8_t> bytes);
std::vector<std::string> read_pc_scene_names(std::span<const std::uint8_t> bytes);
// The returned view borrows the provided resource buffer.
std::optional<std::string_view> read_ps3_scene_config(std::span<const std::uint8_t> bytes);
TextureInfo read_texture_info(std::span<const std::uint8_t> bytes);
SplitTexture read_split_texture(const ArchiveReader& archive, std::string_view entry);
std::vector<HavokHeader> find_havok_headers(std::span<const std::uint8_t> bytes);
std::vector<HavokSection> read_havok_sections(std::span<const std::uint8_t> bytes, const HavokHeader& header);
OggFirstPage read_ogg_first_page(std::span<const std::uint8_t> bytes);
MsfcHeader read_msfc_header(std::span<const std::uint8_t> prefix, std::uint64_t file_bytes);
std::vector<SceneBundle> match_scene_bundles(const ArchiveInventory& scenes, const ArchiveInventory& geometry,
                                             const ArchiveInventory* scripts = nullptr);
void inspect_asset(std::string_view entry, std::span<const std::uint8_t> bytes, std::ostream& out);
void inspect_audio(const std::filesystem::path& path, std::ostream& out);
void inspect_scene_bundles(const std::filesystem::path& folder, std::ostream& out);

}

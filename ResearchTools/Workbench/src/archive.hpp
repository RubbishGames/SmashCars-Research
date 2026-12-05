#pragma once

#include <cstdint>
#include <cstddef>
#include <filesystem>
#include <iosfwd>
#include <string>
#include <string_view>
#include <vector>

namespace research {

struct ResourcePacket {
    std::uint32_t stored_offset;
    std::uint32_t stored_size;
    std::uint32_t decoded_offset;
    std::uint32_t encoding;
};

struct Resource {
    std::string name;
    std::uint32_t decoded_size;
    std::uint32_t raw_packets = 0;
    std::uint32_t rle_packets = 0;
    std::uint32_t lz_packets = 0;
    std::vector<ResourcePacket> packets;
};

struct ArchiveInventory {
    std::uint32_t index_bytes;
    std::uint32_t payload_base;
    std::vector<Resource> resources;
};

class ArchiveReader {
public:
    explicit ArchiveReader(std::filesystem::path path);
    const ArchiveInventory& inventory() const { return inventory_; }
    std::vector<std::uint8_t> read(std::string_view name,
                                   std::size_t output_limit = 256u * 1024 * 1024) const;
private:
    std::filesystem::path path_;
    ArchiveInventory inventory_;
};

ArchiveInventory inventory_archive(const std::filesystem::path& path);
void inspect_resource(const std::filesystem::path& path, std::string_view filter, std::ostream& out);

}

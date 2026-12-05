#pragma once
#include <cstdint>
#include <iosfwd>
#include <span>
#include <vector>

namespace research {

struct RgbaImage {
    std::uint32_t width;
    std::uint32_t height;
    std::vector<std::uint8_t> pixels;
};

RgbaImage decode_pc_texture(std::span<const std::uint8_t> bytes, unsigned mip = 0);
void write_tga(const RgbaImage& image, std::ostream& out);

}

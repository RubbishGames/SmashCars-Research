#include "texture_preview.hpp"
#include "assets.hpp"

#include <algorithm>
#include <array>
#include <ostream>
#include <stdexcept>

namespace research {
namespace {
using Byte = std::uint8_t;
using Bytes = std::span<const Byte>;
using Color = std::array<Byte, 4>;
constexpr std::uint32_t bgra = 21, bc1 = 0x31545844, bc2 = 0x33545844, bc3 = 0x35545844;

std::uint64_t little(Bytes bytes)
{
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < bytes.size(); ++i) value |= std::uint64_t(bytes[i]) << (8 * i);
    return value;
}

Color rgb565(std::uint64_t value)
{
    const auto r = (value >> 11) & 31, g = (value >> 5) & 63, b = value & 31;
    return {Byte((r << 3) | (r >> 2)), Byte((g << 2) | (g >> 4)), Byte((b << 3) | (b >> 2)), 255};
}

Color blend(Color a, Color b, unsigned weight, unsigned divisor)
{
    Color color{};
    for (std::size_t i = 0; i < color.size(); ++i) color[i] = Byte((a[i] * weight + b[i] * (divisor - weight)) / divisor);
    return color;
}

std::array<Color, 16> decode_block(Bytes block, std::uint32_t format)
{
    const auto rgb = block.last(8);
    const auto a = little(rgb.first(2)), b = little(rgb.subspan(2, 2));
    Color first = rgb565(a), second = rgb565(b);
    const auto opaque = format != bc1 || a > b;
    const std::array<Color, 4> palette{first, second, opaque ? blend(first, second, 2, 3) : blend(first, second, 1, 2),
                                       opaque ? blend(first, second, 1, 3) : Color{}};
    const auto indices = little(rgb.last(4));
    const auto explicit_alpha = format == bc2 ? little(block.first(8)) : 0;
    std::array<Byte, 8> alphas{};
    std::uint64_t alpha_indices = 0;
    if (format == bc3) {
        alphas[0] = block[0];
        alphas[1] = block[1];
        const auto steps = alphas[0] > alphas[1] ? 7u : 5u;
        for (unsigned i = 1; i < steps; ++i)
            alphas[i + 1] = Byte(((steps - i) * alphas[0] + i * alphas[1]) / steps);
        if (steps == 5) alphas[7] = 255;
        alpha_indices = little(block.subspan(2, 6));
    }
    std::array<Color, 16> pixels{};
    for (unsigned i = 0; i < pixels.size(); ++i) {
        pixels[i] = palette[(indices >> (2 * i)) & 3];
        if (format == bc2) pixels[i][3] = Byte(((explicit_alpha >> (4 * i)) & 15) * 17);
        if (format == bc3) pixels[i][3] = alphas[(alpha_indices >> (3 * i)) & 7];
    }
    return pixels;
}
}

RgbaImage decode_pc_texture(Bytes bytes, unsigned mip)
{
    const auto header = read_envelope(bytes);
    if (header.kind != AssetEnvelopeKind::pc) throw std::runtime_error("Texture preview supports PC envelopes");
    const auto info = read_texture_info(bytes);
    const auto format = info.format_code;
    if (info.faces != 1 || mip >= info.mip_field || info.width > 4096 || info.height > 4096 ||
        (format != bgra && format != bc1 && format != bc2 && format != bc3))
        throw std::runtime_error("Texture preview requires a supported 2D format and valid mip level");
    auto payload = bytes.subspan(header.payload_offset, header.payload_size);
    const std::size_t block_size = format == bc1 ? 8 : 16;
    std::size_t selected_size = 0, offset = 0, total = 0;
    for (unsigned level = 0; level < info.mip_field; ++level) {
        const std::size_t w = std::max(1u, info.width >> level), h = std::max(1u, info.height >> level);
        const auto size = format == bgra ? w * h * 4 : ((w + 3) / 4) * ((h + 3) / 4) * block_size;
        if (level == mip) { offset = total; selected_size = size; }
        total += size;
    }
    if (total != payload.size()) throw std::runtime_error("Texture mip sizes do not match the payload");
    payload = payload.subspan(offset, selected_size);
    RgbaImage image{std::max(1u, info.width >> mip), std::max(1u, info.height >> mip), {}};
    image.pixels.resize(std::size_t(image.width) * image.height * 4);
    if (format == bgra) {
        for (std::size_t i = 0; i < payload.size(); i += 4) {
            image.pixels[i] = payload[i + 2];
            image.pixels[i + 1] = payload[i + 1];
            image.pixels[i + 2] = payload[i];
            image.pixels[i + 3] = payload[i + 3];
        }
        return image;
    }
    std::size_t read = 0;
    for (unsigned y = 0; y < image.height; y += 4) {
        for (unsigned x = 0; x < image.width; x += 4, read += block_size) {
            const auto pixels = decode_block(payload.subspan(read, block_size), format);
            for (unsigned dy = 0; dy < 4 && y + dy < image.height; ++dy)
                for (unsigned dx = 0; dx < 4 && x + dx < image.width; ++dx) {
                    const auto& pixel = pixels[dy * 4 + dx];
                    auto dest = std::span(image.pixels).subspan((std::size_t(y + dy) * image.width + x + dx) * 4, 4);
                    std::copy(pixel.begin(), pixel.end(), dest.begin());
                }
        }
    }
    return image;
}

void write_tga(const RgbaImage& image, std::ostream& out)
{
    if (!image.width || !image.height || image.width > 65535 || image.height > 65535 ||
        image.pixels.size() != std::size_t(image.width) * image.height * 4)
        throw std::runtime_error("Invalid TGA image dimensions or pixel count");
    std::array<Byte, 18> header{};
    header[2] = 2;
    header[12] = Byte(image.width); header[13] = Byte(image.width >> 8);
    header[14] = Byte(image.height); header[15] = Byte(image.height >> 8);
    header[16] = 32; header[17] = 0x28;
    out.write(reinterpret_cast<const char*>(header.data()), header.size());
    auto bgra_pixels = image.pixels;
    for (std::size_t i = 0; i < bgra_pixels.size(); i += 4) std::swap(bgra_pixels[i], bgra_pixels[i + 2]);
    out.write(reinterpret_cast<const char*>(bgra_pixels.data()), static_cast<std::streamsize>(bgra_pixels.size()));
    if (!out) throw std::runtime_error("Could not write TGA");
}

}

#include "assets.hpp"
#include "room_model.hpp"
#include "route_compiler.hpp"
#include "texture_preview.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace research;
namespace {
void check(bool pass, const char* label) { if (!pass) throw std::runtime_error(label); }

template<class Operation>
void rejects(Operation action)
{
    try { action(); }
    catch (const std::exception&) { return; }
    throw std::runtime_error("Expected rejected input");
}

void put(std::vector<std::uint8_t>& bytes, std::size_t at, std::uint32_t value, unsigned width = 4)
{
    for (unsigned i = 0; i < width; ++i) bytes.at(at + i) = static_cast<std::uint8_t>(value >> (8 * i));
}

std::vector<std::uint8_t> texture(std::uint32_t format, unsigned width, unsigned height, unsigned levels,
                                  const std::vector<std::uint8_t>& payload)
{
    const std::size_t body = 64, footer = body + payload.size() + 20;
    std::vector<std::uint8_t> bytes(footer + 28);
    put(bytes, 0, 0x11223344); put(bytes, 4, 56); put(bytes, 48, static_cast<std::uint32_t>(payload.size()));
    std::ranges::copy(payload, bytes.begin() + static_cast<std::ptrdiff_t>(body));
    put(bytes, footer, 0x6c627476);
    put(bytes, footer + 4, width, 2); put(bytes, footer + 6, height, 2);
    put(bytes, footer + 12, format); put(bytes, footer + 17, levels, 1);
    return bytes;
}

void test_rendering()
{
    const auto partial = decode_pc_texture(texture(0x31545844, 3, 2, 1, {0,0,255,255,3,0,0,0}));
    check(partial.pixels.size() == 24 && partial.pixels[3] == 0 && partial.pixels[7] == 255, "BC1 clipping and alpha");
    auto bc2 = std::vector<std::uint8_t>(16);
    bc2[0] = 0xf8;
    bc2[9] = 0xf8;
    const auto explicit_alpha = decode_pc_texture(texture(0x33545844, 2, 1, 1, bc2));
    check(explicit_alpha.pixels[0] == 255 && explicit_alpha.pixels[3] == 136 && explicit_alpha.pixels[7] == 255,
          "BC2 alpha nibbles");
    auto bc3 = std::vector<std::uint8_t>(16);
    bc3[0] = 200; bc3[1] = 60; bc3[2] = 2;
    const auto interpolated = decode_pc_texture(texture(0x35545844, 1, 1, 1, bc3));
    check(interpolated.pixels[3] == 180, "BC3 interpolation");
    bc3[0] = 60; bc3[1] = 200; bc3[2] = 7;
    check(decode_pc_texture(texture(0x35545844, 1, 1, 1, bc3)).pixels[3] == 255, "BC3 explicit alpha endpoint");

    std::vector<std::uint8_t> linear(20, 0);
    linear[16] = 11; linear[17] = 22; linear[18] = 33; linear[19] = 44;
    const auto mip = decode_pc_texture(texture(21, 2, 2, 2, linear), 1);
    check(mip.width == 1 && mip.height == 1 && mip.pixels == std::vector<std::uint8_t>({33,22,11,44}), "BGRA subresource");
    std::ostringstream tga;
    write_tga(mip, tga);
    const auto serialized = tga.str();
    check(serialized.size() == 22 && serialized[17] == 0x28 && serialized[18] == 11 && serialized[21] == 44,
          "TGA header and byte order");
    rejects([] { decode_pc_texture(texture(21, 4, 4, 1, {0,0,0,0})); });
}

void test_audio()
{
    std::vector<std::uint8_t> bytes(58, 0);
    put(bytes, 0, 0x5367674f);
    put(bytes, 26, 1, 1); put(bytes, 27, 30, 1);
    constexpr std::string_view identifier = "\x01vorbis";
    std::ranges::copy(identifier, bytes.begin() + 28);
    put(bytes, 39, 2, 1);
    put(bytes, 40, 44100);
    put(bytes, 56, 0xb8, 1); put(bytes, 57, 1, 1);
    const auto audio = read_ogg_first_page(bytes);
    check(audio.channels == 2 && audio.sample_rate == 44100 && audio.page_bytes == 58, "Vorbis ID metadata");
    put(bytes, 57, 0, 1);
    rejects([&] { read_ogg_first_page(bytes); });
}

void test_room()
{
    RoomModel room("host", 2);
    room.join("guest");
    rejects([&] { room.join("extra"); });
    room.ready("host", true);
    rejects([&] { room.begin("host"); });
    room.ready("guest", true);
    rejects([&] { room.begin("guest"); });
    room.begin("host");
    rejects([&] { room.ready("guest", false); });
    room.loaded("guest");
    room.loaded("guest");
    check(room.stage() == RoomStage::loading, "No start without all participants");
    room.loaded("host");
    check(room.stage() == RoomStage::running, "Loading barrier");
    const auto notices = room.take_notices();
    check(notices.size() == 8 && notices.back().event == RoomEvent::started && room.take_notices().empty(),
          "Lifecycle notices");
    room.leave("guest");
    check(room.stage() == RoomStage::closed && room.participants().empty(), "Active participant departure");
    rejects([&] { room.join("guest"); });
}

void test_route()
{
    std::istringstream input("0 0 0 4 start\n0 0 20 4 checkpoint\n30 0 20 4 road\n30 0 0 4 checkpoint\n");
    const auto points = read_route(input);
    const auto route = compile_route(points);
    check(route.triangles.size() == 8 && route.vertices.size() == 10 && route.length_m == 100 &&
          route.checkpoints.size() == 2, "Route mesh and gates");
    check(route.vertices.back().v == route.length_m && route.vertices.front().position.x == route.vertices[8].position.x,
          "Closed UV seam");
    check(route.start.forward.z == 1 && std::abs(route.checkpoints.front().half_width - std::sqrt(8)) < 1e-9,
          "Gate orientation and span");
    std::ostringstream obj, layout, project;
    write_route_obj(route, obj);
    write_route_layout(route, layout);
    write_trackstudio_project(route, project);
    check(obj.str().find("f 1/1 3/3 2/2") != std::string::npos &&
          layout.str().find("trackstudio-research-route-v1") != std::string::npos, "Portable route outputs");
    std::istringstream tsmap(project.str());
    std::string line;
    for (int i = 0; i < 4; ++i) std::getline(tsmap, line);
    std::getline(tsmap, line);
    std::istringstream materials(line);
    unsigned painted = 0, mat = 0;
    while (materials >> mat) painted += mat;
    check(painted > 100 && project.str().find("\"checkpoint\" \"Checkpoint 2\"") != std::string::npos,
          "TrackStudio project lanes and markers");
    auto crossed = points;
    std::swap(crossed[1], crossed[2]);
    rejects([&] { compile_route(crossed); });
    auto too_wide = points;
    too_wide[0].width = 90;
    rejects([&] { compile_route(too_wide); });
}
}

int main()
{
    try {
        test_audio();
        test_rendering();
        test_room();
        test_route();
        std::cout << "Audio metadata, texture decoding, room lifecycle and route compilation checks passed.\n";
        return 0;
    } catch (const std::exception& err) {
        std::cerr << err.what() << '\n';
        return 1;
    }
}

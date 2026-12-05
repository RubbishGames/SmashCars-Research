#include "assets.hpp"
#include "vehicle_config.hpp"

#include <iostream>
#include <stdexcept>

using namespace research;
namespace {

void check(bool valid, const char* label)
{
    if (!valid) throw std::runtime_error(label);
}

template<class Operation>
void fails(Operation operation, std::string_view expected)
{
    try {
        operation();
    } catch (const std::runtime_error& err) {
        check(std::string_view(err.what()).find(expected) != std::string_view::npos, err.what());
        return;
    }
    throw std::runtime_error("Expected failure");
}

void put(std::string& data, std::size_t at, std::uint32_t value, ByteOrder order = ByteOrder::little)
{
    for (unsigned i = 0; i < 4; ++i) {
        const auto shift = (order == ByteOrder::little ? i : 3 - i) * 8;
        data.at(at + i) = static_cast<char>(value >> shift);
    }
}

std::span<const std::uint8_t> bytes(const std::string& data)
{
    return {reinterpret_cast<const std::uint8_t*>(data.data()), data.size()};
}

void test_envelopes()
{
    std::string compact(80, '\0');
    constexpr auto big = ByteOrder::big;
    put(compact, 0, 0x12000004, big);
    put(compact, 4, 0x11223344, big);
    put(compact, 8, 1, big);
    put(compact, 12, 49, big);
    put(compact, 20, 49, big);
    put(compact, 24, 28, big);
    put(compact, 36, 5, big);
    compact.replace(44, 5, "a.tex");
    compact.replace(52, 4, "vtbl");
    put(compact, 60, 128, big);
    put(compact, 64, 64, big);
    put(compact, 68, 6, big);
    put(compact, 76, 0x86, big);
    const auto envelope = read_envelope(bytes(compact));
    check(envelope.kind == AssetEnvelopeKind::compact && envelope.order == big &&
          envelope.name == "a.tex" && envelope.payload_offset == 52 && envelope.payload_size == 28, "Compact envelope");
    const auto tex = read_texture_info(bytes(compact));
    check(tex.width == 128 && tex.height == 64 && tex.format_code == 0x86 && tex.mip_field == 6, "PS3 texture metadata");
    put(compact, 24, 29, big);
    fails([&] { read_envelope(bytes(compact)); }, "payload span");

    std::string pc(96, '\0');
    put(pc, 0, 0x11223344);
    put(pc, 4, 56);
    put(pc, 24, 48);
    put(pc, 36, 1);
    put(pc, 48, 32);
    pc.replace(56, 8, "foo.tex\0", 8);
    check(read_pc_scene_names(bytes(pc)) == std::vector<std::string>{"foo.tex"}, "PC SBF name table");
    pc[63] = 'x';
    fails([&] { read_pc_scene_names(bytes(pc)); }, "Unterminated");

    const std::string config = "common_data_list = {'shared'}";
    std::string script(68 + config.size(), '\0');
    put(script, 0, 0x12000004, big);
    put(script, 4, 0x11223344, big);
    put(script, 8, 1, big);
    put(script, 12, 55, big);
    put(script, 20, 55, big);
    put(script, 24, static_cast<std::uint32_t>(12 + config.size()), big);
    put(script, 36, 11, big);
    script.replace(44, 11, "scripts.sbf");
    script.replace(56, 4, "cfg\0", 4);
    put(script, 64, static_cast<std::uint32_t>(config.size()), big);
    script.replace(68, config.size(), config);
    const auto text = read_ps3_scene_config(bytes(script));
    check(text && *text == config, "PS3 scene config");
    put(script, 64, 999, big);
    fails([&] { read_ps3_scene_config(bytes(script)); }, "record length");
}

void test_collision_and_audio()
{
    std::string havok(120, '\0');
    havok.replace(0, 8, "\x57\xe0\xe0\x57\x10\xc0\xc0\x10", 8);
    havok[16] = 4;
    havok[17] = 1;
    put(havok, 20, 1);
    havok.replace(40, 14, "Havok-6.1.0-r1", 14);
    havok.replace(64, 8, "__data__");
    put(havok, 84, 112);
    for (std::size_t offset = 88; offset < 112; offset += 4) put(havok, offset, 8);
    const auto packs = find_havok_headers(bytes(havok));
    check(packs.size() == 1 && packs[0].sections == 1 && packs[0].pointer_width == 4, "Havok header");
    const auto sections = read_havok_sections(bytes(havok), packs[0]);
    check(sections.size() == 1 && sections[0].name == "__data__" && sections[0].end == 8, "Havok sections");
    put(havok, 108, 9);
    fails([&] { read_havok_sections(bytes(havok), packs[0]); }, "section bounds");

    std::string ogg(35, '\0');
    ogg.replace(0, 4, "OggS");
    ogg[26] = 1;
    ogg[27] = 7;
    ogg.replace(28, 7, "\x01vorbis", 7);
    check(read_ogg_first_page(bytes(ogg)).codec == "Vorbis", "Ogg page");
    ogg.pop_back();
    fails([&] { read_ogg_first_page(bytes(ogg)); }, "Truncated Ogg");

    std::string msfc(64, '\0');
    constexpr auto big = ByteOrder::big;
    msfc.replace(0, 4, "MSFC");
    put(msfc, 4, 3, big);
    put(msfc, 8, 1, big);
    put(msfc, 12, 16, big);
    put(msfc, 16, 44100, big);
    const auto sound = read_msfc_header(bytes(msfc), 80);
    check(sound.data_bytes == 16 && sound.rate_field == 44100 && sound.coding_field == 3, "MSFC metadata");
    fails([&] { read_msfc_header(bytes(msfc), 79); }, "data span");
}

void test_catalogs()
{
    ArchiveInventory scenes{}, geometry{}, scripts{};
    scenes.resources.push_back(Resource{"/mp01/mp01.sbf"});
    geometry.resources.push_back(Resource{"/DEADBEEF_mp01.sbf.geomdata"});
    geometry.resources.push_back(Resource{"/miss_123_mp01.sbf.geomdata"});
    scripts.resources.push_back(Resource{"/mp01/scripts.sbf"});
    const auto bundles = match_scene_bundles(scenes, geometry, &scripts);
    check(bundles.size() == 1 && bundles[0].geometry.size() == 1 && bundles[0].scripts.size() == 1, "Scene pairing");
    const auto deps = read_common_dependencies("--[=[common_data_list={'fake'}]=]\n"
                                               "common_data_list = {'world', -- comment\n 'props',}");
    check(deps && *deps == std::vector<std::string>{"world","props"}, "Literal dependencies");
    check(!read_common_dependencies("common_data_list = {'a' .. 'b'}"), "Must not evaluate Lua");
    const auto cars = read_lua_vehicle_catalog("return {{name='car_a', mesh='body_a',\n"
                                               "-- mp_name='fake',\n mp_name='public_a', "
                                               "colors={{name='white'}}, meshonly='shell_a',"
                                               "mp_virus_run_name='virus_a'}}");
    check(cars.size() == 1 && cars[0].id == "car_a" && cars[0].mesh == "body_a" &&
          cars[0].multiplayer_id == "public_a" && cars[0].virus_run_id == "virus_a", "Vehicle catalog");
}
}

int main()
{
    try {
        test_envelopes();
        test_collision_and_audio();
        test_catalogs();
        std::cout << "Asset envelope, texture, Havok, audio, scene and vehicle catalog checks passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

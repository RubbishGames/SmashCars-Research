#include "archive.hpp"
#include "assets.hpp"
#include "evidence.hpp"
#include "room_model.hpp"
#include "route_compiler.hpp"
#include "texture_preview.hpp"
#include "vehicle_config.hpp"
#include "vehicle_physics.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <system_error>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

namespace fs = std::filesystem;

namespace {
std::string utf8(const fs::path& value)
{
    const auto u8 = value.u8string();
    return {u8.begin(), u8.end()};
}

void scan_vehicle_archive(const fs::path& path, std::ostream& out)
{
    const research::ArchiveReader archive(path);
    std::size_t members = 0, hits = 0;
    for (const auto& entry : archive.inventory().resources) {
        if (!entry.decoded_size) continue;
        const auto raw = archive.read(entry.name);
        const auto text = std::string_view(reinterpret_cast<const char*>(raw.data()), raw.size());
        ++members;
        for (const auto key : research::vehicle_property_names()) {
            if (const auto offset = text.find(key); offset != text.npos) {
                out << utf8(path.filename()) << '\t' << entry.name << '\t' << key << '\t' << offset << '\n';
                ++hits;
            }
        }
    }
    out << utf8(path.filename()) << "\tMembers scanned: " << members << "\tMember/property hits: " << hits << '\n';
}

void print_suspension(const research::SuspensionResult& result, bool csv)
{
    std::cout << std::setprecision(std::numeric_limits<double>::max_digits10);
    if (csv) {
        std::cout << "time_s,road_m,displacement_m,velocity_m_per_s,acceleration_m_per_s2\n";
        for (const auto& s : result.samples)
            std::cout << s.time_s << ',' << s.road_m << ',' << s.displacement_m << ','
                      << s.velocity_m_per_s << ',' << s.acceleration_m_per_s2 << '\n';
        return;
    }
    double peak_travel = 0, peak_acceleration = 0;
    for (const auto& sample : result.samples) {
        peak_travel = std::max(peak_travel, std::abs(sample.displacement_m - sample.road_m));
        peak_acceleration = std::max(peak_acceleration, std::abs(sample.acceleration_m_per_s2));
    }
    std::cout << "Independent sprung-mass rig (SI)\nNatural frequency (Hz): " << result.natural_frequency_hz
              << "\nDamping ratio: " << result.damping_ratio << "\nStatic sag (m): " << result.static_sag_m
              << "\nPeak relative travel (m): " << peak_travel << "\nPeak acceleration (m/s^2): "
              << peak_acceleration << "\nSamples: " << result.samples.size() << '\n';
}

float parse_scale(const fs::path& argument)
{
    const auto text = utf8(argument);
    float scale{};
    const auto [end, status] = std::from_chars(text.data(), text.data() + text.size(), scale);
    if (status != std::errc{} || end != text.data() + text.size())
        throw std::invalid_argument("Expected a numeric scale");
    return scale;
}

void print_vehicle_fields(std::string_view record, std::span<const research::PropertyField> fields)
{
    std::cout << std::setprecision(std::numeric_limits<float>::max_digits10);
    for (const auto& field : fields)
        std::cout << record << '\t' << "0x" << std::hex << field.offset << std::dec << '\t' << field.value << '\n';
}

void write_new(const fs::path& path, std::string_view bytes)
{
    if (bytes.size() > std::numeric_limits<DWORD>::max()) throw std::runtime_error("Output exceeds write limit");
    const auto file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "Could not create new output file");
    DWORD written = 0;
    const auto success = WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
    const auto error = success ? ERROR_WRITE_FAULT : GetLastError();
    CloseHandle(file);
    if (!success || written != bytes.size()) {
        DeleteFileW(path.c_str());
        throw std::system_error(static_cast<int>(error), std::system_category(), "Could not complete output file");
    }
}

void run_room_demo()
{
    research::RoomModel room("host", 4);
    room.join("guest");
    room.ready("host", true);
    room.ready("guest", true);
    room.begin("host");
    room.loaded("guest");
    room.loaded("host");
    for (const auto& notice : room.take_notices())
        std::cout << research::room_event_name(notice.event) << '\t' << notice.participant << '\n';
}

constexpr auto usage = R"(Usage:
  smash_research index DATABASE EXPORT_DIR [--instructions CSV] [--rtti FILE]
  smash_research stats DATABASE
  smash_research find DATABASE NAME_OR_ADDRESS
  smash_research catalog DATABASE SUBSYSTEM_STRUCTURE_OR_CONFIDENCE
  smash_research strings DATABASE TEXT
  smash_research rtti DATABASE TYPE_OR_ID
  smash_research show DATABASE ADDRESS
  smash_research asm DATABASE ADDRESS
  smash_research diagnose DATABASE ADDRESS
  smash_research resource FILE [PATH_FILTER]
  smash_research payload ARCHIVE EXACT_PATH
  smash_research asset ARCHIVE EXACT_PATH
  smash_research scenes GAME_FOLDER
  smash_research audio FILE
  smash_research cars PC_SCRIPTS_ARCHIVE
  smash_research texture-pair ARCHIVE EXACT_TEX_PATH
  smash_research collision ARCHIVE EXACT_SBF_PATH
  smash_research vehicle-scan ARCHIVE [ARCHIVE ...]
  smash_research vehicle-property KEY SCALE f!VALUE
  smash_research vehicle-spring-init SCALE [f!STRENGTH f!DAMPING]
  smash_research vehicle-sim PROFILE [--csv]
  smash_research texture-preview PC_TEXTURE_ARCHIVE EXACT_TEX_PATH OUTPUT_TGA [MIP]
  smash_research room-demo
  smash_research route-obj INPUT_ROUTE OUTPUT_OBJ
  smash_research route-layout INPUT_ROUTE OUTPUT_JSON
  smash_research route-tsmap INPUT_ROUTE OUTPUT_TSMAP
)";
}

int wmain(int argc, wchar_t* argv[])
{
    if (argc == 2 && std::wstring_view(argv[1]) == L"--help") {
        std::cout << usage;
        return 0;
    }
    try {
        if (argc == 2 && std::wstring_view(argv[1]) == L"room-demo") {
            run_room_demo();
            return 0;
        }
        if (argc < 3) throw std::invalid_argument("Missing command or input path");
        const auto command = std::wstring_view(argv[1]);
        const auto input = fs::path(argv[2]);
        if (command == L"index") {
            if (argc < 4 || (argc - 4) % 2) throw std::invalid_argument("Expected the export directory and option/value pairs");
            fs::path instructions, rtti;
            for (int i = 4; i < argc; i += 2) {
                const auto option = std::wstring_view(argv[i]);
                if (option == L"--instructions" && instructions.empty()) instructions = argv[i + 1];
                else if (option == L"--rtti" && rtti.empty()) rtti = argv[i + 1];
                else throw std::invalid_argument("Unknown or repeated index option");
            }
            research::Evidence::build(input, argv[3], instructions, rtti);
            research::Evidence(input).stats(std::cout);
        } else if (command == L"vehicle-scan") {
            for (int i = 2; i < argc; ++i) scan_vehicle_archive(argv[i], std::cout);
        } else if (command == L"vehicle-property" && argc == 5) {
            const auto result = research::inspect_vehicle_property(utf8(argv[2]), parse_scale(argv[3]), utf8(argv[4]));
            print_vehicle_fields(result.record, std::span(result.fields).first(result.count));
        } else if (command == L"vehicle-spring-init" && (argc == 3 || argc == 5)) {
            const auto scale = parse_scale(input);
            const auto fields = argc == 5 ? research::inspect_initial_spring(scale, utf8(argv[3]), utf8(argv[4]))
                                         : research::inspect_initial_spring(scale);
            print_vehicle_fields("spring", fields);
        } else if (command == L"vehicle-sim" && (argc == 3 || argc == 4)) {
            const bool csv = argc == 4 && std::wstring_view(argv[3]) == L"--csv";
            if (argc == 4 && !csv) throw std::invalid_argument("Expected optional --csv");
            std::ifstream stream(input);
            if (!stream) throw std::runtime_error("Could not open suspension profile");
            print_suspension(research::simulate_suspension(research::read_suspension_profile(stream)), csv);
        } else if (command == L"texture-preview" && (argc == 5 || argc == 6)) {
            unsigned mip = 0;
            if (argc == 6) {
                const auto text = utf8(argv[5]);
                const auto [finish, ec] = std::from_chars(text.data(), text.data() + text.size(), mip);
                if (ec != std::errc{} || finish != text.data() + text.size())
                    throw std::invalid_argument("Expected a nonnegative mip level");
            }
            const auto data = research::ArchiveReader(input).read(utf8(argv[3]));
            const auto image = research::decode_pc_texture(data, mip);
            std::ostringstream output;
            research::write_tga(image, output);
            write_new(argv[4], output.view());
            std::cout << "Wrote " << image.width << 'x' << image.height << " TGA\n";
        } else if ((command == L"route-obj" || command == L"route-layout" || command == L"route-tsmap") && argc == 4) {
            std::ifstream stream(input);
            if (!stream) throw std::runtime_error("Could not open authored route");
            const auto points = research::read_route(stream);
            const auto route = research::compile_route(points);
            std::ostringstream output;
            output.imbue(std::locale::classic());
            if (command == L"route-obj") research::write_route_obj(route, output);
            else if (command == L"route-layout") research::write_route_layout(route, output);
            else research::write_trackstudio_project(route, output);
            write_new(argv[3], output.view());
            std::cout << "Compiled " << route.triangles.size() << " triangles and "
                      << route.checkpoints.size() << " checkpoints\n";
        } else if (command == L"resource") {
            if (argc > 4) throw std::invalid_argument("Expected a file and optional path filter");
            research::inspect_resource(input, argc == 4 ? utf8(argv[3]) : "", std::cout);
        } else if (command == L"asset" && argc == 4) {
            const auto member = utf8(argv[3]);
            const auto data = research::ArchiveReader(input).read(member);
            research::inspect_asset(member, data, std::cout);
        } else if (command == L"scenes" && argc == 3) {
            research::inspect_scene_bundles(input, std::cout);
        } else if (command == L"audio" && argc == 3) {
            research::inspect_audio(input, std::cout);
        } else if (command == L"cars" && argc == 3) {
            const auto catalog = research::ArchiveReader(input).read("/_tbl_cars.lua");
            auto cars = research::read_lua_vehicle_catalog(
                {reinterpret_cast<const char*>(catalog.data()), catalog.size()});
            std::cout << "Vehicle ID\tMesh\tMesh-only\tMultiplayer ID\tVirus Run ID\n";
            for (const auto& car : cars)
                std::cout << car.id << '\t' << car.mesh << '\t' << car.mesh_only << '\t'
                          << car.multiplayer_id << '\t' << car.virus_run_id << '\n';
        } else if (command == L"texture-pair" && argc == 4) {
            const auto texture = research::read_split_texture(research::ArchiveReader(input), utf8(argv[3]));
            std::cout << texture.info.width << 'x' << texture.info.height
                      << ", mip field " << texture.info.mip_field << ", format code " << texture.info.format_code
                      << "\nPaired resource: " << texture.data_envelope.name
                      << "\nPayload bytes: " << texture.data_envelope.payload_size << '\n';
        } else if (command == L"collision" && argc == 4) {
            const auto data = research::ArchiveReader(input).read(utf8(argv[3]));
            for (const auto& header : research::find_havok_headers(data)) {
                std::cout << header.version << " at " << header.offset << '\n';
                for (const auto& section : research::read_havok_sections(data, header))
                    std::cout << "  " << section.name << '\t' << section.data_offset << '\t'
                              << section.local_fixups << '/' << section.global_fixups << '/'
                              << section.virtual_fixups << '/' << section.exports << '/'
                              << section.imports << '/' << section.end << '\n';
            }
        } else if (command == L"payload" && argc == 4) {
            const auto data = research::ArchiveReader(input).read(utf8(argv[3]));
            std::cout << data.size() << " decoded bytes\n" << std::hex << std::setfill('0');
            for (std::size_t i = 0; i < data.size() && i < 192; ++i) {
                if (i % 16 == 0) std::cout << std::setw(4) << i << "  ";
                std::cout << std::setw(2) << unsigned(data[i]) << (i % 16 == 15 ? '\n' : ' ');
            }
            if (data.size() % 16 && data.size() < 192) std::cout << '\n';
        } else if (command == L"stats" && argc == 3) {
            research::Evidence(input).stats(std::cout);
        } else if (argc == 4) {
            const auto query = utf8(argv[3]);
            if (query.empty()) throw std::invalid_argument("Search text or address is empty");
            const research::Evidence db(input);
            if (command == L"find") db.find(query, std::cout);
            else if (command == L"catalog") db.catalog(query, std::cout);
            else if (command == L"strings") db.strings(query, std::cout);
            else if (command == L"rtti") db.rtti(query, std::cout);
            else if (command == L"show") db.show(query, std::cout);
            else if (command == L"asm") db.assembly(query, std::cout);
            else if (command == L"diagnose") db.diagnose(query, std::cout);
            else throw std::invalid_argument("Unknown command");
        } else {
            throw std::invalid_argument("Unknown command or wrong number of arguments");
        }
        return 0;
    } catch (const std::invalid_argument& err) {
        std::cerr << "Error: " << err.what() << '\n' << usage;
        return 2;
    } catch (const std::exception& err) {
        std::cerr << "Error: " << err.what() << '\n';
        return 1;
    }
}

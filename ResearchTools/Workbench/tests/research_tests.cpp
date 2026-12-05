#include "archive.hpp"
#include "csv.hpp"
#include "evidence.hpp"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;
using namespace research;

namespace {
void check(bool valid, const char* message)
{
    if (!valid) throw std::runtime_error(message);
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

struct Scratch {
    fs::path path = fs::current_path() / ("research-test-" + std::to_string(GetCurrentProcessId()));
    Scratch() { check(fs::create_directory(path), "Could not reserve test directory"); }
    ~Scratch() { std::error_code ignored; fs::remove_all(path, ignored); }
};

void write(const fs::path& path, std::string_view data)
{
    std::ofstream out(path, std::ios::binary);
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    check(bool(out), "Fixture write failed");
}

void put(std::string& data, std::size_t offset, std::uint32_t value)
{
    for (unsigned i = 0; i < 4; ++i) data.at(offset + i) = static_cast<char>(value >> (i * 8));
}

void test_archive(const fs::path& dir)
{
    std::string index(96, '\0'), header(36, '\0');
    header.replace(0, 6, "jkGA\x05\0", 6);
    put(header, 8, 0x00020004);
    put(header, 24, 96);
    put(header, 28, 132);
    put(header, 32, 16);
    put(index, 0, 12);
    put(index, 4, 36);
    put(index, 8, 64);
    put(index, 16, 1);
    index.replace(36, 4, "jkR\0", 4);
    put(index, 40, 0x02000000);
    put(index, 52, 2);
    put(index, 56, 0x02000008);
    index.replace(64, 5, "m.sbf", 5);
    put(index, 72, 4);
    put(index, 84, 0x40000000);
    put(index, 88, 4);
    put(index, 92, 0xffffffff);
    const auto archive = dir / "fixture.ga";
    const auto make = [&](std::string directory, std::string_view payload) {
        std::uint32_t seed = static_cast<std::uint32_t>(directory.size());
        for (char& byte : directory) {
            seed = seed * 1664525u + 1013904223u;
            byte ^= static_cast<char>(seed + (seed >> 8) + (seed >> 16));
        }
        write(archive, header + directory + std::string(payload));
    };
    make(index, "data");
    const auto inventory = inventory_archive(archive);
    check(inventory.resources.size() == 1 && inventory.resources.front().name == "/m.sbf"
          && inventory.resources.front().decoded_size == 4 && inventory.resources.front().raw_packets == 1,
          "Wrong resource inventory");
    std::ostringstream report;
    inspect_resource(archive, "m.sbf", report);
    check(report.str().find("PS3 header tag") != std::string::npos, "Wrong platform header tag");
    check(ArchiveReader(archive).read("M.SBF") == std::vector<std::uint8_t>{'d','a','t','a'}, "Raw packet");
    fails([&] { ArchiveReader(archive).read("m.sbf", 3); }, "output limit");
    put(index, 72, 0x10000002);
    make(index, "\xc4" "a");
    check(ArchiveReader(archive).read("m.sbf") == std::vector<std::uint8_t>{'a','a','a','a'}, "RLE packet");
    put(index, 72, 0x20000005);
    make(index, "\xfe" "a" "\xfe\x03\x01");
    check(ArchiveReader(archive).read("m.sbf") == std::vector<std::uint8_t>{'a','a','a','a'}, "Overlap LZ packet");
    make(index, "\xfe" "a" "\xfe\x03\x02");
    fails([&] { ArchiveReader(archive).read("m.sbf"); }, "back-reference");
    put(index, 80, 1000);
    make(index, "data");
    fails([&] { inventory_archive(archive); }, "packet");
}

void test_evidence(const fs::path& dir)
{
    write(dir / "functions.csv", "address,name,signature,body_bytes,thunk\n00400010,Probe,unknown,1,false\n");
    write(dir / "calls.csv", "caller_entry,callsite,target,reference_type,callee\n"
                            "00400010,00400010,EXTERNAL:1,COMPUTED_CALL,Sample\n");
    write(dir / "strings.csv", "address,value\n00400011,\"Lua, \"\"probe\"\"\"\n");
    write(dir / "string_xrefs.csv", "string_address,value,reference_from,function_entry\n"
                                   "00400011,\"Lua, \"\"probe\"\"\",00400010,00400010\n");
    write(dir / "all_functions.c.txt", "// ===== 00400010 Probe =====\r\nvoid Probe(void) { }\r\r\n");
    write(dir / "instructions.csv", "function_entry,address,bytes,mnemonic,flow,operands\n"
                                    "00400010,00400010,ffd0,CALL,COMPUTED_CALL,EAX\n");
    write(dir / "types.txt", "rttiDef | size | name\nDEADBEEF | 12 | class Probe\n");
    const auto db_path = dir / "evidence.sqlite";
    Evidence::build(db_path, dir, dir / "instructions.csv", dir / "types.txt");
    fails([&] { Evidence::build(db_path, dir); }, "Could not create new database");
    const Evidence db(db_path);
    std::ostringstream output;
    db.find("0x400010", output);
    db.strings("lua, \"probe\"", output);
    db.rtti("Probe", output);
    db.show("400010", output);
    db.assembly("400010", output);
    db.diagnose("400010", output);
    const auto report = output.str();
    for (const auto* expected : {"00400010\tProbe", "Lua, \"probe\"", "deadbeef\t12\tclass Probe",
                                "void Probe", "EXTERNAL:1", "1 decoded instructions", "CALL\tEAX\tCOMPUTED_CALL"})
        check(report.find(expected) != report.npos, expected);
    fails([&] { db.show("00400011", output); }, "No indexed function");
    write(dir / "calls.csv", "bad header\n");
    const auto invalid = dir / "invalid.sqlite";
    fails([&] { Evidence::build(invalid, dir); }, "Unexpected header");
    check(!fs::exists(invalid), "Partial database was retained");
}
}

int main()
{
    try {
        std::istringstream csv("\"one, two\",\"quoted \"\"value\"\"\",\"two\r\nlines\"\r\n");
        check(csv_record(csv) == std::vector<std::string>{"one, two","quoted \"value\"","two\r\nlines"}, "CSV escaping");
        check(csv_record(csv).empty(), "CSV EOF");
        fails([] { std::istringstream invalid("\"misformed"); csv_record(invalid); }, "Unclosed CSV");
        fails([] { address32("garbage"); }, "hexadecimal");
        const Scratch scratch;
        test_archive(scratch.path);
        test_evidence(scratch.path);
        std::cout << "CSV, archive and SQLite fixture checks passed.\n";
        return 0;
    } catch (const std::exception& err) {
        std::cerr << err.what() << '\n';
        return 1;
    }
}

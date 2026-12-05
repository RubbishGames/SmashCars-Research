#include "evidence.hpp"
#include "csv.hpp"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <winsqlite/winsqlite3.h>

#include <array>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>

namespace research {
namespace {
namespace fs = std::filesystem;
constexpr int schema_id = 1397576274;

class Database {
public:
    Database(const fs::path& path, int mode)
    {
        const auto utf8 = path.u8string();
        if (sqlite3_open_v2(reinterpret_cast<const char*>(utf8.c_str()), &handle_, mode, nullptr) != SQLITE_OK) {
            const std::string error = handle_ ? sqlite3_errmsg(handle_) : "Out of memory";
            sqlite3_close(handle_);
            throw std::runtime_error(error);
        }
    }
    ~Database() { sqlite3_close(handle_); }
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    sqlite3* get() const { return handle_; }
    void execute(const char* sql) const
    {
        if (sqlite3_exec(handle_, sql, nullptr, nullptr, nullptr) != SQLITE_OK)
            throw std::runtime_error(sqlite3_errmsg(handle_));
    }
private:
    sqlite3* handle_ = nullptr;
};

class Statement {
public:
    Statement(const Database& db, const char* sql) : db_(db.get())
    {
        check(sqlite3_prepare_v2(db_, sql, -1, &statement_, nullptr));
    }
    ~Statement() { sqlite3_finalize(statement_); }
    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;

    void bind(int index, std::string_view value)
    {
        check(sqlite3_bind_text64(statement_, index, value.empty() ? "" : value.data(),
                                  value.size(), SQLITE_TRANSIENT, SQLITE_UTF8));
    }
    bool row()
    {
        const auto result = sqlite3_step(statement_);
        if (result == SQLITE_DONE) return false;
        if (result == SQLITE_ROW) return true;
        check(result);
        return false;
    }
    void insert()
    {
        if (row()) throw std::runtime_error("Unexpected row from write statement");
        check(sqlite3_reset(statement_));
    }
    std::string text(int column) const
    {
        const auto* value = sqlite3_column_text(statement_, column);
        return value ? std::string(reinterpret_cast<const char*>(value),
                                   static_cast<std::size_t>(sqlite3_column_bytes(statement_, column))) : "";
    }
    int columns() const { return sqlite3_column_count(statement_); }
    int integer(int column) const { return sqlite3_column_int(statement_, column); }
private:
    void check(int result)
    {
        if (result != SQLITE_OK) throw std::runtime_error(sqlite3_errmsg(db_));
    }
    sqlite3* db_;
    sqlite3_stmt* statement_ = nullptr;
};

void table(const Database& db, std::ostream& out, const char* sql, std::string_view filter = {},
           std::string_view address = {})
{
    Statement statement(db, sql);
    if (!filter.empty()) statement.bind(1, filter);
    if (!address.empty()) statement.bind(2, address);
    bool any = false;
    while (statement.row()) {
        any = true;
        for (int column = 0; column < statement.columns(); ++column) {
            if (column) out << '\t';
            out << statement.text(column);
        }
        out << '\n';
    }
    if (!any) out << "None recorded.\n";
}

void import_csv(const Database& db, const fs::path& input, const std::vector<std::string>& header,
                const char* insert)
{
    std::ifstream stream(input, std::ios::binary);
    if (!stream) throw std::runtime_error("Could not open CSV " + input.filename().string());
    if (csv_record(stream) != header) throw std::runtime_error("Unexpected header in " + input.filename().string());
    Statement statement(db, insert);
    for (auto fields = csv_record(stream); !fields.empty(); fields = csv_record(stream)) {
        if (fields.size() != header.size()) throw std::runtime_error("Wrong field count in " + input.filename().string());
        for (std::size_t i = 0; i < fields.size(); ++i) statement.bind(static_cast<int>(i + 1), fields[i]);
        statement.insert();
    }
}

void import_pseudocode(const Database& db, const fs::path& input)
{
    std::ifstream stream(input, std::ios::binary);
    if (!stream) throw std::runtime_error("Could not open all_functions.c.txt");
    Statement statement(db, "INSERT INTO pseudocode VALUES(?1,?2)");
    std::string address, code, line;
    const auto save = [&] {
        if (address.empty()) return;
        statement.bind(1, address);
        statement.bind(2, code);
        statement.insert();
    };
    constexpr std::string_view marker = "// ===== ";
    while (std::getline(stream, line)) {
        while (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.starts_with(marker) && line.ends_with(" =====") &&
            line.size() > marker.size() + 8 && line[marker.size() + 8] == ' ') {
            save();
            address = address32(std::string_view(line).substr(marker.size(), 8));
            code.clear();
        } else if (!address.empty()) {
            code.append(line).push_back('\n');
        }
    }
    if (stream.bad()) throw std::runtime_error("Could not read pseudocode");
    save();
}

std::string_view trim(std::string_view value)
{
    const auto first = value.find_first_not_of(" \t\r");
    if (first == value.npos) return {};
    return value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
}

void import_rtti(const Database& db, const fs::path& input)
{
    std::ifstream stream(input, std::ios::binary);
    if (!stream) throw std::runtime_error("Could not open RTTI type table");
    Statement statement(db, "INSERT INTO rtti VALUES(?1,?2,?3)");
    std::size_t count = 0;
    for (std::string line; std::getline(stream, line);) {
        const auto first = line.find('|');
        if (first == line.npos) continue;
        const auto second = line.find('|', first + 1);
        const auto key = trim(std::string_view(line).substr(0, first));
        if (key == "rttiDef") continue;
        if (key.size() != 8 || second == line.npos) throw std::runtime_error("Malformed RTTI record");
        const auto size = trim(std::string_view(line).substr(first + 1, second - first - 1));
        const auto name = trim(std::string_view(line).substr(second + 1));
        if (size.empty() || size.find_first_not_of("0123456789") != size.npos || name.empty())
            throw std::runtime_error("Malformed RTTI size or type name");
        statement.bind(1, address32(key));
        statement.bind(2, size);
        statement.bind(3, name);
        statement.insert();
        ++count;
    }
    if (!count || stream.bad()) throw std::runtime_error("Could not read RTTI records");
}

void require_function(const Database& db, std::string_view address)
{
    Statement statement(db, "SELECT 1 FROM functions WHERE address=?1");
    statement.bind(1, address);
    if (!statement.row()) throw std::runtime_error("No indexed function at " + std::string(address));
}

constexpr auto schema = R"sql(
    PRAGMA application_id=1397576274;
    PRAGMA user_version=1;
    CREATE TABLE functions(address TEXT PRIMARY KEY, name TEXT, signature TEXT, body_bytes INTEGER, thunk TEXT);
    CREATE TABLE calls(caller TEXT REFERENCES functions(address), site TEXT, target TEXT, kind TEXT, name TEXT);
    CREATE TABLE strings(address TEXT, value TEXT);
    CREATE TABLE xrefs(address TEXT, value TEXT, site TEXT, function TEXT);
    CREATE TABLE pseudocode(address TEXT PRIMARY KEY REFERENCES functions(address), code TEXT);
    CREATE TABLE instructions(function TEXT REFERENCES functions(address), address TEXT, bytes TEXT,
                              mnemonic TEXT, flow TEXT, operands TEXT, PRIMARY KEY(function,address));
    CREATE TABLE rtti(id TEXT, size INTEGER, name TEXT);
    CREATE TABLE hypotheses(address TEXT PRIMARY KEY, label TEXT);
    INSERT INTO hypotheses VALUES
      ('00498e70','Suspension parameter processing'), ('00423880','Level mesh processing'),
      ('0061e590','Multiplayer Lua binding registration'), ('00696030','Room creation processing'),
      ('00695ec0','Room joining processing'), ('00695e00','Room searching'),
      ('004341e0','Connection handoff processing'), ('00433ea0','Lobby state reset'),
      ('0061c7d0','sc2net.Manager binding registration');
)sql";
}

struct Evidence::Impl {
    explicit Impl(const fs::path& path) : db(path, SQLITE_OPEN_READONLY)
    {
        Statement identity(db, "PRAGMA application_id");
        Statement version(db, "PRAGMA user_version");
        if (!identity.row() || identity.integer(0) != schema_id || !version.row() || version.integer(0) != 1)
            throw std::runtime_error("Unsupported research database");
        Statement catalog(db, "SELECT 1 FROM sqlite_master WHERE type='table' AND name='rea_procedures'");
        has_rea = catalog.row();
    }
    Database db;
    bool has_rea = false;
};

Evidence::Evidence(const fs::path& path) : impl_(new Impl(path)) {}
Evidence::~Evidence() { delete impl_; }

void Evidence::build(const fs::path& path, const fs::path& source, const fs::path& instructions,
                     const fs::path& rtti_path)
{
    // Reserve a new filename atomically so neither imports nor retries overwrite user data.
    const auto file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), "Could not create new database");
    CloseHandle(file);
    try {
        const Database db(path, SQLITE_OPEN_READWRITE);
        db.execute("PRAGMA foreign_keys=ON; BEGIN IMMEDIATE;");
        db.execute(schema);
        import_csv(db, source / "functions.csv", {"address","name","signature","body_bytes","thunk"},
                   "INSERT INTO functions VALUES(?1,?2,?3,?4,?5)");
        import_csv(db, source / "calls.csv", {"caller_entry","callsite","target","reference_type","callee"},
                   "INSERT INTO calls VALUES(?1,?2,?3,?4,?5)");
        import_csv(db, source / "strings.csv", {"address","value"}, "INSERT INTO strings VALUES(?1,?2)");
        import_csv(db, source / "string_xrefs.csv", {"string_address","value","reference_from","function_entry"},
                   "INSERT INTO xrefs VALUES(?1,?2,?3,?4)");
        import_pseudocode(db, source / "all_functions.c.txt");
        if (!instructions.empty())
            import_csv(db, instructions, {"function_entry","address","bytes","mnemonic","flow","operands"},
                       "INSERT INTO instructions VALUES(?1,?2,?3,?4,?5,?6)");
        if (!rtti_path.empty()) import_rtti(db, rtti_path);
        Statement coverage(db, "SELECT count(*) = (SELECT count(*) FROM pseudocode) AND count(*)>0 FROM functions");
        if (!coverage.row() || !coverage.integer(0)) throw std::runtime_error("Function and pseudocode coverage differ");
        db.execute(
            "CREATE INDEX caller_index ON calls(caller,site); CREATE INDEX target_index ON calls(target,site);"
            "CREATE INDEX xref_index ON xrefs(function,site); COMMIT;");
    } catch (...) {
        std::error_code ignored;
        fs::remove(path, ignored);
        throw;
    }
}

void Evidence::stats(std::ostream& out) const
{
    table(impl_->db, out,
          "SELECT 'Functions',count(*) FROM functions UNION ALL SELECT 'Pseudocode blocks',count(*) FROM pseudocode "
          "UNION ALL SELECT 'Recorded calls',count(*) FROM calls UNION ALL SELECT 'Strings',count(*) FROM strings "
          "UNION ALL SELECT 'String references',count(*) FROM xrefs UNION ALL SELECT 'RTTI records',count(*) FROM rtti "
          "UNION ALL SELECT 'Instruction rows',count(*) FROM instructions "
          "UNION ALL SELECT 'Functions with instruction evidence',count(DISTINCT function) FROM instructions");
    if (impl_->has_rea) {
        table(impl_->db, out, "SELECT 'REA ' || status,count(*) FROM rea_procedures GROUP BY status "
              "UNION ALL SELECT 'Research annotations',count(*) FROM research_annotations "
              "UNION ALL SELECT 'REA call records',count(*) FROM rea_calls");
    }
}

void Evidence::find(std::string_view query, std::ostream& out) const
{
    std::string filter(query);
    try { filter = address32(query); } catch (const std::runtime_error&) {}
    table(impl_->db, out,
          "SELECT f.address,f.name,f.signature,coalesce(h.label,'') FROM functions f "
          "LEFT JOIN hypotheses h USING(address) WHERE f.address=?2 OR instr(lower(f.name),lower(?1))>0 "
          "OR instr(lower(h.label),lower(?1))>0 ORDER BY (f.address=?2) DESC,f.address LIMIT 100", query, filter);
}

void Evidence::strings(std::string_view query, std::ostream& out) const
{
    table(impl_->db, out,
          "SELECT address,value FROM strings WHERE instr(lower(value),lower(?1))>0 ORDER BY address LIMIT 100", query);
}

void Evidence::catalog(std::string_view query, std::ostream& out) const
{
    if (!impl_->has_rea) throw std::runtime_error("This database does not contain a REA catalog");
    if (query.empty()) throw std::invalid_argument("Expected a name, address, subsystem or confidence");
    std::string key(query);
    try { key = address32(query); } catch (const std::runtime_error&) {}
    table(impl_->db, out,
          "SELECT r.address,coalesce(a.proposed_name,r.name,''),coalesce(a.subsystem,'unclassified'),"
          "coalesce(a.confidence,'unverified'),r.status,r.source,coalesce(a.structures,'') "
          "FROM rea_procedures r LEFT JOIN research_annotations a USING(address) "
          "WHERE lower(r.address)=lower(?2) OR instr(lower(r.name),lower(?1))>0 "
          "OR instr(lower(a.proposed_name),lower(?1))>0 OR lower(a.subsystem)=lower(?1) "
          "OR lower(a.confidence)=lower(?1) OR lower(r.status)=lower(?1) "
          "OR instr(lower(a.structures),lower(?1))>0 ORDER BY (lower(r.address)=lower(?2)) DESC,r.address LIMIT 100",
          query, key);
}

void Evidence::rtti(std::string_view query, std::ostream& out) const
{
    table(impl_->db, out,
          "SELECT id,size,name FROM rtti WHERE instr(lower(name),lower(?1))>0 OR id=lower(?1) ORDER BY name LIMIT 100", query);
}

void Evidence::show(std::string_view input, std::ostream& out) const
{
    const auto address = address32(input);
    const auto& db = impl_->db;
    require_function(db, address);
    out << "Ghidra listing signature and supplied hypothesis\n";
    table(db, out, "SELECT address,name,signature,coalesce(label,'') FROM functions LEFT JOIN hypotheses USING(address) WHERE address=?1", address);
    if (impl_->has_rea) {
        out << "\nREA source and evidence classification\n";
        table(db, out, "SELECT r.source,r.status,coalesce(a.subsystem,'unclassified'),"
              "coalesce(a.confidence,'unverified'),coalesce(a.structures,''),coalesce(a.evidence,''),"
              "coalesce(r.member,'') FROM rea_procedures r LEFT JOIN research_annotations a USING(address) "
              "WHERE r.address=?1", address);
    }
    out << "\nIncoming references (caller, site, reference type)\n";
    table(db, out, "SELECT caller,site,kind FROM calls WHERE target=?1 ORDER BY caller,site", address);
    out << "\nOutgoing references (site, target, reference type, callee)\n";
    table(db, out, "SELECT site,target,kind,name FROM calls WHERE caller=?1 ORDER BY site,target", address);
    out << "\nString references (site, address, text)\n";
    table(db, out, "SELECT site,address,value FROM xrefs WHERE function=?1 ORDER BY site,address", address);
    out << (impl_->has_rea ? "\nREA/Ghidra pseudocode\n" : "\nGhidra pseudocode\n");
    table(db, out, "SELECT trim(code,char(10)) FROM pseudocode WHERE address=?1", address);
}

void Evidence::assembly(std::string_view input, std::ostream& out) const
{
    const auto address = address32(input);
    const auto& db = impl_->db;
    require_function(db, address);
    out << "Ghidra instruction evidence (address, bytes, mnemonic, operands, flow)\n";
    table(db, out, "SELECT address,bytes,mnemonic,operands,flow FROM instructions WHERE function=?1 "
                   "ORDER BY address", address);
}

void Evidence::diagnose(std::string_view input, std::ostream& out) const
{
    const auto address = address32(input);
    const auto& db = impl_->db;
    require_function(db, address);
    table(db, out, "SELECT address,signature,body_bytes || ' bytes' FROM functions WHERE address=?1", address);
    out << "Translation status: unverified. Confirm calling convention, stack cleanup, object layout and dependencies.\n";
    out << "\nCalls with external or unindexed targets (site, target, reference type, callee)\n";
    table(db, out, "SELECT c.site,c.target,c.kind,c.name FROM calls c LEFT JOIN functions f ON f.address=c.target "
                   "WHERE c.caller=?1 AND f.address IS NULL ORDER BY c.site,c.target", address);
    Statement coverage(db, "SELECT count(*) FROM instructions WHERE function=?1");
    coverage.bind(1, address);
    if (!coverage.row() || !coverage.integer(0)) {
        out << "\nNo assembly evidence imported for this function. Instruction coverage is unknown.\n";
        return;
    }
    out << "\nAssembly coverage: " << coverage.integer(0) << " decoded instructions.\n";
    out << "Mnemonic inventory (single-function listing, including untranslated instructions)\n";
    table(db, out, "SELECT lower(mnemonic),count(*) FROM instructions WHERE function=?1 "
                   "GROUP BY lower(mnemonic) ORDER BY count(*) DESC,lower(mnemonic)", address);
    out << "\nInstructions needing manual review (heuristic, first 80 rows)\n";
    table(db, out, "SELECT address,bytes,mnemonic,operands,flow FROM instructions WHERE function=?1 AND ("
                   "lower(flow) LIKE '%computed%' OR lower(flow) LIKE '%terminal%' OR "
                   "lower(mnemonic) GLOB 'f*' OR lower(mnemonic) IN ('int','sysenter','syscall','iret','lock') OR "
                   "lower(operands) GLOB '*[fg]s:*' OR lower(operands) LIKE '%xmm%' OR "
                   "lower(operands) LIKE '%ymm%' OR lower(operands) LIKE '%zmm%') ORDER BY address LIMIT 80", address);
}

}

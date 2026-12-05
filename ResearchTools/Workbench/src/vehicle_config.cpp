#include "vehicle_config.hpp"

#include <cctype>
#include <stdexcept>

namespace research {
namespace {
enum class Kind { identifier, quoted, symbol };

struct Token {
    Kind kind;
    std::string value;
};

std::size_t long_bracket(std::string_view lua, std::size_t start)
{
    if (start >= lua.size() || lua[start] != '[') return 0;
    auto end = start + 1;
    while (end < lua.size() && lua[end] == '=') ++end;
    return end < lua.size() && lua[end] == '[' ? end - start + 1 : 0;
}

std::size_t skip_long(std::string_view lua, std::size_t start, std::size_t width)
{
    const auto end = lua.find("]" + std::string(width - 2, '=') + "]", start + width);
    if (end == lua.npos) throw std::runtime_error("Unterminated Lua long bracket");
    return end + width;
}

std::vector<Token> tokens(std::string_view lua)
{
    std::vector<Token> result;
    for (std::size_t at = 0; at < lua.size();) {
        const auto ch = static_cast<unsigned char>(lua[at]);
        if (std::isspace(ch)) { ++at; continue; }
        if (lua.substr(at, 2) == "--") {
            at += 2;
            if (const auto width = long_bracket(lua, at)) at = skip_long(lua, at, width);
            else {
                at = lua.find_first_of("\r\n", at);
                if (at == lua.npos) break;
            }
            continue;
        }
        if (const auto width = long_bracket(lua, at)) {
            at = skip_long(lua, at, width);
            result.push_back({Kind::symbol, "[long string]"});
            continue;
        }
        if (ch == '\'' || ch == '"') {
            std::string value;
            ++at;
            while (at < lua.size() && static_cast<unsigned char>(lua[at]) != ch) {
                if (lua[at] == '\\' && at + 1 < lua.size()) {
                    // Keep unknown escapes verbatim. Catalog IDs normally use plain characters.
                    const auto following = lua[at + 1];
                    if (following == '\\' || static_cast<unsigned char>(following) == ch) ++at;
                }
                value.push_back(lua[at++]);
            }
            if (at == lua.size()) throw std::runtime_error("Unterminated Lua quoted string");
            ++at;
            result.push_back({Kind::quoted, std::move(value)});
            continue;
        }
        if (std::isalpha(ch) || ch == '_') {
            const auto start = at++;
            while (at < lua.size() && (std::isalnum(static_cast<unsigned char>(lua[at])) || lua[at] == '_')) ++at;
            result.push_back({Kind::identifier, std::string(lua.substr(start, at - start))});
            continue;
        }
        result.push_back({Kind::symbol, std::string(1, lua[at++])});
    }
    return result;
}

bool is_symbol(const Token& token, std::string_view value)
{
    return token.kind == Kind::symbol && token.value == value;
}
}

std::optional<std::vector<std::string>> read_common_dependencies(std::string_view lua)
{
    const auto input = tokens(lua);
    for (std::size_t i = 0; i + 2 < input.size(); ++i) {
        if (input[i].kind != Kind::identifier || input[i].value != "common_data_list" ||
            !is_symbol(input[i + 1], "=")) continue;
        if (!is_symbol(input[i + 2], "{")) return std::nullopt;
        std::vector<std::string> result;
        for (std::size_t j = i + 3; j < input.size(); ++j) {
            if (is_symbol(input[j], "}")) return result;
            if (input[j].kind != Kind::quoted) return std::nullopt;
            result.push_back(input[j].value);
            if (++j == input.size()) break;
            if (is_symbol(input[j], "}")) return result;
            if (!is_symbol(input[j], ",") && !is_symbol(input[j], ";")) return std::nullopt;
        }
        return std::nullopt;
    }
    return std::nullopt;
}

std::vector<VehicleCatalogEntry> read_lua_vehicle_catalog(std::string_view lua)
{
    const auto input = tokens(lua);
    std::vector<VehicleCatalogEntry> result, tables;
    for (std::size_t i = 0; i < input.size(); ++i) {
        if (is_symbol(input[i], "{")) tables.emplace_back();
        else if (is_symbol(input[i], "}")) {
            if (tables.empty()) throw std::runtime_error("Unbalanced Lua catalog table");
            auto& table = tables.back();
            if (!table.id.empty() && !table.mesh.empty()) result.push_back(std::move(table));
            tables.pop_back();
        } else if (!tables.empty() && i + 2 < input.size() && input[i].kind == Kind::identifier &&
                   is_symbol(input[i + 1], "=") && input[i + 2].kind == Kind::quoted &&
                   (i + 3 == input.size() || is_symbol(input[i + 3], ",") ||
                    is_symbol(input[i + 3], ";") || is_symbol(input[i + 3], "}"))) {
            auto& table = tables.back();
            const auto& field = input[i].value;
            const auto& value = input[i + 2].value;
            if (field == "name") table.id = value;
            else if (field == "mesh") table.mesh = value;
            else if (field == "meshonly") table.mesh_only = value;
            else if (field == "mp_name") table.multiplayer_id = value;
            else if (field == "mp_virus_run_name") table.virus_run_id = value;
            i += 2;
        }
    }
    if (!tables.empty()) throw std::runtime_error("Unbalanced Lua catalog table");
    return result;
}

}

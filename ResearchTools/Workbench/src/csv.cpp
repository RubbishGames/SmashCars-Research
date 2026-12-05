#include "csv.hpp"

#include <algorithm>
#include <stdexcept>
#include <string_view>

namespace research {

std::vector<std::string> csv_record(std::istream& stream)
{
    if (stream.peek() == EOF) {
        if (stream.bad()) throw std::runtime_error("CSV read failed");
        return {};
    }
    std::vector<std::string> record;
    for (;;) {
        std::string field;
        if (stream.peek() == '"') {
            stream.get();
            for (;;) {
                const auto ch = stream.get();
                if (ch == EOF) throw std::runtime_error("Unclosed CSV field");
                if (ch == '"') {
                    if (stream.peek() != '"') break;
                    stream.get();
                }
                field.push_back(static_cast<char>(ch));
            }
        } else {
            for (auto ch = stream.peek(); ch != EOF && ch != ',' && ch != '\r' && ch != '\n';
                 ch = stream.peek()) {
                if (ch == '"') throw std::runtime_error("Unexpected CSV quote");
                field.push_back(static_cast<char>(stream.get()));
            }
        }
        record.push_back(std::move(field));
        switch (stream.get()) {
        case ',': continue;
        case '\r': if (stream.peek() == '\n') stream.get(); return record;
        case '\n': return record;
        case EOF: if (!stream.bad()) return record; break;
        default: throw std::runtime_error("Unexpected characters after CSV field");
        }
        throw std::runtime_error("CSV read failed");
    }
}

std::string address32(std::string_view value)
{
    if (value.starts_with("0x") || value.starts_with("0X")) value.remove_prefix(2);
    if (value.empty() || value.size() > 8 || value.find_first_not_of("0123456789abcdefABCDEF") != value.npos)
        throw std::runtime_error("Expected a hexadecimal 32-bit address");
    return std::string(8 - value.size(), '0') + lower_ascii(std::string(value));
}

}

#pragma once
#include "ascii.hpp"
#include <istream>
#include <string>
#include <string_view>
#include <vector>

namespace research {
std::vector<std::string> csv_record(std::istream& stream);
std::string address32(std::string_view value);
}

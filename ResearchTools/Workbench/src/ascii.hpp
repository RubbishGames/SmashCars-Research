#pragma once

#include <string>

namespace research {
inline std::string lower_ascii(std::string value)
{
    for (auto& ch : value) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    return value;
}
}

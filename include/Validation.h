#pragma once
#include <string>
#include <cctype>

namespace Validation {
inline std::string trim(const std::string& text) {
    std::size_t a = 0, b = text.size();
    while (a < b && std::isspace(static_cast<unsigned char>(text[a]))) ++a;
    while (b > a && std::isspace(static_cast<unsigned char>(text[b - 1]))) --b;
    return text.substr(a, b - a);
}
inline bool text(const std::string& value, std::size_t max = 10000) {
    return value.size() <= max && !trim(value).empty() && value.find('\0') == std::string::npos;
}
inline bool profile(const std::string& name, int age) {
    return text(name, 100) && age >= 1 && age <= 120;
}
}

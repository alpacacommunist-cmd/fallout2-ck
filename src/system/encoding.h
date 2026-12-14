#pragma once

#include <string>
#include <string_view>

namespace ck::system::encoding {
std::string utf8_to_cp1251(std::string_view utf8);
std::string utf8_to_cp1251(const std::string& utf8);

size_t cp1251_to_utf8(const char* in_cp1251, char* out_utf8, size_t max_size);
} // namespace ck::system::encoding

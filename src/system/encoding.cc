#include "system/common.h"
#include "system/encoding.h"

#include <cstdint>
#include <cstring>
#include <unordered_map>

namespace ck::system::encoding {

namespace {
  // Full Unicode code point mapping for Windows-1251 bytes 0x80..0xFF
  constexpr uint16_t kCp1251ToUnicode[128] = {
      // clang-format off
    // 0x80..0x8F
    0x0402, 0x0403, 0x201A, 0x0453, 0x201E, 0x2026, 0x2020, 0x2021,
    0x20AC, 0x2030, 0x0409, 0x2039, 0x040A, 0x040C, 0x040B, 0x040F,
    // 0x90..0x9F
    0x0452, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
    0x003F, 0x2122, 0x0459, 0x203A, 0x045A, 0x045C, 0x045B, 0x045F,
    // 0xA0..0xAF (0xA8 = Ё, 0xAB = «)
    0x00A0, 0x040E, 0x045E, 0x0408, 0x00A4, 0x0490, 0x00A6, 0x00A7,
    0x0401, 0x00A9, 0x0404, 0x00AB, 0x00AC, 0x00AD, 0x00AE, 0x0407,
    // 0xB0..0xBF (0xB8 = ё, 0xB9 = №, 0xBB = »)
    0x00B0, 0x00B1, 0x0406, 0x0456, 0x0491, 0x00B5, 0x00B6, 0x00B7,
    0x0451, 0x2116, 0x0454, 0x00BB, 0x0458, 0x0405, 0x0455, 0x0457,
    // 0xC0..0xCF (А..П)
    0x0410, 0x0411, 0x0412, 0x0413, 0x0414, 0x0415, 0x0416, 0x0417,
    0x0418, 0x0419, 0x041A, 0x041B, 0x041C, 0x041D, 0x041E, 0x041F,
    // 0xD0..0xDF (Р..Я)
    0x0420, 0x0421, 0x0422, 0x0423, 0x0424, 0x0425, 0x0426, 0x0427,
    0x0428, 0x0429, 0x042A, 0x042B, 0x042C, 0x042D, 0x042E, 0x042F,
    // 0xE0..0xEF (а..п)
    0x0430, 0x0431, 0x0432, 0x0433, 0x0434, 0x0435, 0x0436, 0x0437,
    0x0438, 0x0439, 0x043A, 0x043B, 0x043C, 0x043D, 0x043E, 0x043F,
    // 0xF0..0xFF (р..я)
    0x0440, 0x0441, 0x0442, 0x0443, 0x0444, 0x0445, 0x0446, 0x0447,
    0x0448, 0x0449, 0x044A, 0x044B, 0x044C, 0x044D, 0x044E, 0x044F,
      // clang-format on
  };

  const std::unordered_map<uint32_t, unsigned char>& getUnicodeToCp1251Map() {
    static const auto map = []() {
      std::unordered_map<uint32_t, unsigned char> m;
      m.reserve(128);
      for (size_t i = 0; i < 128; ++i) {
        m[kCp1251ToUnicode[i]] = static_cast<unsigned char>(0x80 + i);
      }

      // Normalize typographic punctuation to ASCII glyphs guaranteed to exist in all FO2 .fon/.aaf fonts
      m[0x00A0] = ' ';  // non-breaking space
      m[0x2013] = '-';  // en-dash (–)
      m[0x2014] = '-';  // em-dash (—)
      m[0x2015] = '-';  // horizontal bar (―)
      m[0x2018] = '\''; // left single quote (‘)
      m[0x2019] = '\''; // right single quote (’)
      m[0x201A] = ',';  // single low-9 quote (‚)
      m[0x201C] = '"';  // left double quote (“)
      m[0x201D] = '"';  // right double quote (”)
      m[0x201E] = '"';  // double low-9 quote („)
      m[0x00AB] = '"';  // left guillemet («)
      m[0x00BB] = '"';  // right guillemet (»)
      m[0x2039] = '\''; // single left angle quote (‹)
      m[0x203A] = '\''; // single right angle quote (›)
      return m;
    }();
    return map;
  }

} // namespace

std::string utf8_to_cp1251(std::string_view utf8) {
  if (std::string_view(ck::system::common::language()) == "english") {
    return std::string(utf8);
  }

  const auto& unicode_map = getUnicodeToCp1251Map();
  std::string result;
  result.reserve(utf8.size());

  size_t i = 0;
  while (i < utf8.size()) {
    unsigned char c = static_cast<unsigned char>(utf8[i]);

    if (c < 0x80) {
      result += static_cast<char>(c);
      i += 1;
      continue;
    }

    uint32_t codepoint = 0;
    size_t seq_len = 0;

    if ((c & 0xE0) == 0xC0 && i + 1 < utf8.size()) {
      codepoint = ((c & 0x1F) << 6) | (static_cast<unsigned char>(utf8[i + 1]) & 0x3F);
      seq_len = 2;
    } else if ((c & 0xF0) == 0xE0 && i + 2 < utf8.size()) {
      codepoint = ((c & 0x0F) << 12) | ((static_cast<unsigned char>(utf8[i + 1]) & 0x3F) << 6) |
                  (static_cast<unsigned char>(utf8[i + 2]) & 0x3F);
      seq_len = 3;
    } else if ((c & 0xF8) == 0xF0 && i + 3 < utf8.size()) {
      codepoint = ((c & 0x07) << 18) | ((static_cast<unsigned char>(utf8[i + 1]) & 0x3F) << 12) |
                  ((static_cast<unsigned char>(utf8[i + 2]) & 0x3F) << 6) |
                  (static_cast<unsigned char>(utf8[i + 3]) & 0x3F);
      seq_len = 4;
    } else {
      // Broken/truncated UTF-8 byte
      result += '?';
      i += 1;
      continue;
    }

    if (codepoint == 0x2026) { // … -> "..."
      result += "...";
    } else {
      auto it = unicode_map.find(codepoint);
      result += (it != unicode_map.end()) ? static_cast<char>(it->second) : '?';
    }

    i += seq_len;
  }

  return result;
}

std::string utf8_to_cp1251(const std::string& utf8) {
  return utf8_to_cp1251(std::string_view(utf8));
}

size_t cp1251_to_utf8(const char* in_cp1251, char* out_utf8, size_t max_size) {
  if (!in_cp1251 || !out_utf8 || max_size == 0) return 0;

  if (std::string_view(ck::system::common::language()) == "english") {
    size_t length = std::strlen(in_cp1251);
    if (length >= max_size) length = max_size - 1;

    std::memcpy(out_utf8, in_cp1251, length);
    out_utf8[length] = '\0';
    return length;
  }

  size_t out_idx = 0;
  for (size_t in_idx = 0; in_cp1251[in_idx] != '\0'; ++in_idx) {
    unsigned char c = static_cast<unsigned char>(in_cp1251[in_idx]);

    if (c < 0x80) {
      if (out_idx + 1 >= max_size) break;
      out_utf8[out_idx++] = static_cast<char>(c);
    } else {
      uint16_t cp = kCp1251ToUnicode[c - 0x80];
      if (cp < 0x0800) {
        if (out_idx + 2 >= max_size) break;
        out_utf8[out_idx++] = static_cast<char>(0xC0 | (cp >> 6));
        out_utf8[out_idx++] = static_cast<char>(0x80 | (cp & 0x3F));
      } else {
        if (out_idx + 3 >= max_size) break;
        out_utf8[out_idx++] = static_cast<char>(0xE0 | (cp >> 12));
        out_utf8[out_idx++] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out_utf8[out_idx++] = static_cast<char>(0x80 | (cp & 0x3F));
      }
    }
  }

  out_utf8[out_idx] = '\0';
  return out_idx;
}

} // namespace ck::system::encoding

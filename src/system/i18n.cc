#include "system/i18n.h"
#include "system/encoding.h"

#include <string>
#include <string_view>
#include <unordered_map>

namespace ck::i18n {
struct StringHash {
  using is_transparent = void;

  size_t operator()(std::string_view sv) const noexcept {
    return std::hash<std::string_view>{}(sv);
  }
};

static std::unordered_map<std::string, std::string, StringHash, std::equal_to<>> translations;

const char* t(const char* key) {
  if (!key) return "";

  if (auto it = translations.find(std::string_view(key)); it != translations.end()) {
    return it->second.c_str();
  }

  return key;
}

void register_string(const char* key, const char* value) {
  if (!key || !value) return;

  ck::i18n::translations[key] = ck::system::encoding::utf8_to_cp1251(std::string_view(value));
}
} // namespace ck::i18n



#ifndef CK_I18N_H
#define CK_I18N_H

namespace ck::i18n {
const char* t(const char* key);
void register_string(const char* key, const char* utf8_value);
}

#endif

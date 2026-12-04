#ifndef CK_MESSAGES_H
#define CK_MESSAGES_H

#include <string_view>

namespace fallout {
    struct MessageList;
}

namespace ck::messages {
    bool has_string(std::string_view msg_file, int msg_id);
    void add_string(std::string_view msg_file, int msg_id, std::string_view text);
    void clear();

    void on_list_loaded(fallout::MessageList* list, const char* path);
    void on_list_free(fallout::MessageList* list);
    const char* on_get_message(fallout::MessageList* list, int num, const char* default_text);
}

#endif

#include "engine/messages.h"
#include "system/encoding.h"

#include <unordered_map>
#include <algorithm>

#include "log.h"
static constexpr logging::Context logger{"ck_messages.cc"};

namespace ck::messages {
    namespace {
        static std::unordered_map<std::string, std::unordered_map<int, std::string>> strings;
        static std::unordered_map<fallout::MessageList *, std::string> list_registry;

        static std::string normalize_path(const std::string &path) {
            std::string result = path;
            std::transform(result.begin(), result.end(), result.begin(), ::tolower);

            for (char &c : result) {
                if (c == '\\') c = '/';
            }

            size_t last_slash = result.find_last_of('/');
            if (last_slash != std::string::npos) result = result.substr(last_slash + 1);

            return result;
        }
    } // namespace

    bool messages_has_string(std::string_view msg_file, int msg_id) {
        std::string file_key = normalize_path(std::string(msg_file));

        auto file_it = strings.find(file_key);
        if (file_it == strings.end()) return false;

        auto& inner_map = file_it->second;
        return inner_map.find(msg_id) != inner_map.end();
    }

	void messages_add_string(std::string_view msg_file, int msg_id, std::string_view text) {
		std::string file_key = normalize_path(std::string(msg_file));
        std::string converted = utf8_to_cp1251(text);
		strings[file_key][msg_id] = converted;

		logger.debug("Registered string for {}: [{}] = {}", file_key, msg_id, text);
	}

	void messages_on_list_loaded(fallout::MessageList* list, const char* path) {
		if (list == nullptr || path == nullptr) return;

		std::string file_key = normalize_path(path);

		if (!list_registry.contains(list)) logger.debug("Bound MessageList {:p} to file: {}", (void*)list, file_key);

		list_registry[list] = file_key;
	}

	void messages_on_list_free(fallout::MessageList* list) {
		if (list != nullptr) list_registry.erase(list);
	}

	const char* messages_on_get_message(fallout::MessageList* list, int num, const char* default_text) {
		if (list == nullptr) return default_text;

		auto list_it = list_registry.find(list);
		if (list_it == list_registry.end()) return default_text;

		const std::string& file_key = list_it->second;

		// if (file_key == "map.msg") {
		// 	logger.debug("Engine requested map.msg ID: {}, current default text: '{}'", num, default_text ? default_text : "NULL");
		// }

		auto file_it = strings.find(file_key);
		if (file_it != strings.end()) {
			auto string_it = file_it->second.find(num);
			if (string_it != file_it->second.end()) return string_it->second.c_str();
		}

		return default_text;
	}

	void messages_clear() {
		strings.clear();
		list_registry.clear();

		logger.info("Runtime message registries cleared");
	}
}

#ifndef CK_LUA_PROXY_STATE_H
#define CK_LUA_PROXY_STATE_H

#include <string>

namespace ck::proxy {
	struct ObjectState {
        int tile = -1;
        int elevation = -1;
        int hp = -1;
        int id = -1;
        int rotation = 0;
        int injuries = 0;
    };

    ObjectState get_object_state(int map_id, const std::string& lua_tag);
}

#endif

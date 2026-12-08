#include "debug/overlay.h"
#include "debug/hexes.h"
#include "debug/render.h"
#include "debug/object_format.h"

#include "experimental/hw_sdl/gpu.h"
#include "system/input/input.h"
#include "utils/fallout/types.h"

#include "geometry/geometry.h"
#include "geometry/landscape.h"
#include "engine/objects.h"
#include "map/ck_map_camera_borders.h"

#include "fallout2-ce/game_sound.h"
#include "fallout2-ce/dbox.h"

#include "log.h"
static constexpr logging::Context logger{"ck_debug_overlay.cc"};

namespace ck::common {
    int current_map_id();
}

namespace fallout {
    enum Rotation : int;

	struct Object;
	struct Rect;

	extern Object* gDude;

	void mouseGetPosition(int* out_x, int* out_y);
    void inputEventQueueReset();
    void keyboardReset();

    int tileGetTileInDirection(int tile, Rotation rotation, int distance);

	int  tileFromScreenXY(int x, int y, bool ignoreBounds);
	void tileWindowRefresh();

	void displayMonitorAddMessage(const char* str);

	bool isExitGridAt(int tile, int elevation);
	char* objectGetName(Object* obj);
	Object* _obj_blocking_at(Object* excludeObj, int tile_num, MapElevation elev);
	int objectSetLocation(Object* obj, int tile, MapElevation elevation, Rect* rect);

    // svga.cc
    int screenGetWidth();
    int screenGetHeight();

    // map.cc
    bool isoDisable();
    bool isoEnable();

    // worldmap.cc
    enum City : int;
    int wmTeleportToArea(City areaIdx);
}

static bool _needs_refresh = false;
static bool _camera_square_drawn = false;
static bool _area_visibility_switch = true;
static bool _scan_enabled = false;

// different modes, WIP
enum class ExportMode {
    FULL_DUMP,
    LUA_TILES,
    COUNT = 2 
};
static ExportMode export_mode = ExportMode::FULL_DUMP;

static bool ck_is_tile_blocking(int tile) {
    fallout::Object* blocker = fallout::_obj_blocking_at(nullptr, tile, f_types::map_elevation(fallout::gElevation));
    return blocker != nullptr && ck::utils::types::object_type(blocker) != fallout::OBJ_TYPE_CRITTER;
}

static HexState ck_hex_state_for_tile(int tile) {
    return ck_is_tile_blocking(tile) ? HexState::BLOCKER : HexState::WALKABLE;
}

static void mode_main_export() {
    std::vector<ckDebugHex*> selected_hexes = ck_debug_overlay_selected_hexes();

    if (selected_hexes.empty()) {
        logger.info("no hexes selected!");
        return;
    }

    using ExportFunc = void(*)(const std::vector<ckDebugHex*>&);

    static const ExportFunc export_handlers[] = {
        ck::debug::export_full_dump,
        ck::debug::export_lua_tiles
    };

    int mode_index = static_cast<int>(export_mode);

    export_handlers[mode_index](selected_hexes);
}

static void mode_main_teleport_to_map() {
    int windowX = (fallout::screenGetWidth() / 2);
    int windowY = (fallout::screenGetHeight() / 2);

    fallout::isoDisable();

    std::string doneText = "Done";
    std::string cancelText = "Cancel";
    std::string title = "Map ID";

    const char* currentDescription = "tst";

    fallout::keyboardReset();
    const char* result = fallout::showDescriptionInputDialog(
        title.data(),
        currentDescription,
        29,
        windowX,
        windowY,
        doneText.data(),
        cancelText.data());

    if (result != nullptr) {
        try {
            int map_id = std::stoi(result);

            logger.info("MAP ID: {}", result);

            fallout::wmTeleportToArea(static_cast<fallout::City>(map_id));
            _needs_refresh = true;
        }
        catch (const std::exception& exc) {
            logger.error("Invalid map ID format or range");
        }
    }

    // small window
    // const char* result = fallout::showInputDialog("MAP ID", windowX, windowY, "Done");

    fallout::isoEnable();
    ck::input::reset();
}

static void mode_main_paint() {
    const bool isSelectPressed = ck::input::shift() && ck::input::pressed(CK_KEY_W);
    const bool isClearPressed  = ck::input::shift() && ck::input::pressed(CK_KEY_X);

    if (!isSelectPressed && !isClearPressed) return;

    int mouseX, mouseY;
    fallout::mouseGetPosition(&mouseX, &mouseY);
    int currentMouseTile = fallout::tileFromScreenXY(mouseX, mouseY, fallout::gElevation);

    if (currentMouseTile == -1) return;

    ckDebugHex* hex = ck_debug_overlay_find_hex(currentMouseTile);

    if (isSelectPressed) {
        if (hex == nullptr) {
            if (ck_is_tile_blocking(currentMouseTile))
                ck_debug_overlay_add_hex(currentMouseTile, HexState::TRANSITION);
            else
                ck_debug_overlay_add_hex(currentMouseTile, HexState::SELECTED);
            return;
        }

        switch (hex->state) {
            case HexState::BLOCKER:  hex->switch_to(HexState::TRANSITION); break;
            case HexState::WALKABLE: hex->switch_to(HexState::SELECTED);   break;
            default: break;
        }
    }

    else if (isClearPressed && hex != nullptr) {
        switch (hex->state) {
            case HexState::TRANSITION: hex->switch_to(HexState::BLOCKER); break;
            case HexState::SELECTED:   hex->switch_to(ck_hex_state_for_tile(hex->tile)); break;
            default: break;
        }
    }
}

static int _last_dude_tile = -1;
static void mode_main_dude_scan() {
    if (!_scan_enabled) return;

    fallout::Object *dude = fallout::gDude;
    if (dude == nullptr) return;
    if (dude->tile == _last_dude_tile) return;

    _last_dude_tile = dude->tile;

    const int radius = 3;

    for (int direction = 0; direction < 6; direction++) {
        for (int distance = 1; distance <= radius; distance++) {
            int tile = fallout::tileGetTileInDirection(dude->tile, static_cast<fallout::Rotation>(direction), distance);

            if (!hexGridTileIsValid(tile)) continue;
            if (ck_debug_overlay_find_hex(tile) != nullptr) continue;

            ck_debug_overlay_add_hex(tile, ck_hex_state_for_tile(tile));
        }
    }
}

static void change_export_mode() {
    export_mode =
        static_cast<ExportMode>((static_cast<int>(export_mode) + 1) % static_cast<int>(ExportMode::COUNT));

    if (export_mode == ExportMode::FULL_DUMP)
        fallout::displayMonitorAddMessage("Overlay Export Mode: FULL DUMP");
    else if (export_mode == ExportMode::LUA_TILES)
        fallout::displayMonitorAddMessage("Overlay Export Mode: LUA_TILES");
}

static void mode_main_clear_all() {
	ck_debug_overlay_clear_hexes();

	_camera_square_drawn = false;
	_needs_refresh = true;
}

static void mode_main_clear_selected() {
	ck_debug_overlay_clear_hexes_by_state(HexState::SELECTED);
	ck_debug_overlay_clear_hexes_by_state(HexState::TRANSITION);
	fallout::soundPlayFile("iisxxxx1");

	_needs_refresh = true;
}

static void mode_main_toggle_hidden_in_rect() {
	std::vector<ckDebugHex*> selected_hexes = ck_debug_overlay_selected_hexes();

	std::vector<int> selected_tiles;
	for (auto* hex : selected_hexes) selected_tiles.push_back(hex->tile);

	HexRect rect = geometry_build_rect_from_points(selected_tiles);
	if (!rect.is_valid()) return;

	_area_visibility_switch = !_area_visibility_switch;

	ck_landscape_toggle_visibility_in_rect(rect, _area_visibility_switch);

	_needs_refresh = true;
}

static void ck_toggle_camera_square() {
	if (_camera_square_drawn) {
		ck_debug_overlay_clear_hexes_by_state(HexState::CAMERA);

		_camera_square_drawn = false;
		_needs_refresh = true;

		return;
	}

	if (!ck_map_has_camera_borders(ck::common::current_map_id())) return;

	const CkCameraBorders& borders = ck_map_get_camera_borders(ck::common::current_map_id());

	// tileX = gridWidth - 1 - tile % gridWidth; -> tile % gridWidth = gridWidth - 1 - tileX;
	// tileY = tile / gridWidth; -> tile = tileY * gridWidth + (tile % gridWidth);
	int grid_width = fallout::tileGetHexGridWidth();
	auto to_tile = [grid_width](int x, int y) {
		return y * grid_width + (grid_width - 1 - x);
	};

    for (int x = borders.left; x <= borders.right; ++x) {
        ck_debug_overlay_add_hex(to_tile(x, borders.top), HexState::CAMERA);
        ck_debug_overlay_add_hex(to_tile(x, borders.bottom), HexState::CAMERA);
    }

    for (int y = borders.top; y <= borders.bottom; ++y) {
        ck_debug_overlay_add_hex(to_tile(borders.left, y), HexState::CAMERA);
        ck_debug_overlay_add_hex(to_tile(borders.right, y), HexState::CAMERA);
    }

	_needs_refresh = true;
	_camera_square_drawn = true;
}

static void remove_selected_objects() {
	std::vector<ckDebugHex*> selected_hexes = ck_debug_overlay_selected_hexes();

	std::vector<int> selected_tiles;
	for (auto* hex : selected_hexes) ck::object::destroy_at(hex->tile);
	_needs_refresh = true;
}


static void ck_teleport_to_tile() {
	int mouseX, mouseY;
	fallout::mouseGetPosition(&mouseX, &mouseY);
	int currentMouseTile = fallout::tileFromScreenXY(mouseX, mouseY, fallout::gElevation);

	objectSetLocation(fallout::gDude, currentMouseTile, f_types::map_elevation(fallout::gDude->elevation), nullptr);
	_needs_refresh = true;
}

static void mode_main() {
    mode_main_paint(); // uses shift+w (select) shift+x(clear)
    mode_main_dude_scan();

    int pressed_key = ck::input::just_pressed_key();
    switch (pressed_key) {
        case CK_KEY_E: {
                           if (ck::input::shift()) mode_main_export();
                           if (ck::input::alt()) change_export_mode();
                           break;
                       }
        case CK_KEY_U: {
                           if (ck::input::shift()) mode_main_clear_all();
                           break;
                       }
        case CK_KEY_V: {
                           if (ck::input::shift()) mode_main_toggle_hidden_in_rect();
                           break;
                       }
        case CK_KEY_C: {
                           if (ck::input::alt()) ck_toggle_camera_square();
                           break;
                       }
        case CK_KEY_D: {
                           if (ck::input::ctrl()) remove_selected_objects();
                           break;
                       }
        case CK_KEY_T: {
                           if (ck::input::alt()) ck_teleport_to_tile();
                           if (ck::input::ctrl()) mode_main_teleport_to_map();
                           break;
                       }
        case CK_KEY_S: {
                           if (ck::input::alt()) _scan_enabled = !_scan_enabled;
                           break;
                       }
    }

    ck::input::update(); // key just pressed
}

static void mode_palette() {
	if (!ck::debug::enabled()) return;
    if (!ck::input::holding_left_mouse_button()) return;

	static int last_tile = -1;
	static unsigned char current_color = 0;

	int mouseX, mouseY;
	fallout::mouseGetPosition(&mouseX, &mouseY);
	int currentMouseTile = fallout::tileFromScreenXY(mouseX, mouseY, fallout::gElevation);

	if (currentMouseTile == last_tile) return;
	last_tile = currentMouseTile;

	ckDebugHex* hex = ck_debug_overlay_find_hex(currentMouseTile);
	const bool holding_shift = ck::input::shift();

	if (hex != nullptr) {
		DebugHexColor color = (hex->state == HexState::CUSTOM)
			? hex->customColor
			: ck_debug_get_color_for_state(hex->state, hex->customColor);

		logger.debug("tile={}, state={}, color= edge: {}, inner: {}", currentMouseTile, (int)hex->state,
				(int)color.edge, (int)color.inner);
	} else {
		if (!holding_shift) return;

		ck_debug_overlay_add_custom_hex(currentMouseTile, { current_color, current_color });
		current_color++;
	}
}

// const char* get_scenery_frm_name(int fid) {
//     if (FID_TYPE(fid) != fallout::OBJ_TYPE_SCENERY) {
//         return "NOT_SCENERY";
//     }
//
//     int artId = fid & 0x0000FFFF;
//
//     const char* name = fallout::artGetFileName(fallout::OBJ_TYPE_SCENERY, artId);
//
//     return (name != nullptr) ? name : "UNKNOWN_FRM";
// }

namespace ck::debug {

static bool _enabled = false;
bool enabled() {
    return _enabled;
}

namespace overlay {
    void update() {
        if (!_enabled) return;

        mode_main();
    }

    void toggle() {
        _enabled = !_enabled;

        if (_enabled) {
            fallout::displayMonitorAddMessage("[CK] Debug Overlay: ON");
            ck::debug::overlay::ui::initialize();

            if (fallout::hwSdl::gpu::enabled()) {
                ck_debug_overlay_set_gpu_visible(true);
            } else {
                _needs_refresh = true;
            }
        } else {
            fallout::displayMonitorAddMessage("[CK] Debug Overlay: OFF");
            ck::debug::overlay::ui::shutdown();

            ck_debug_overlay_render_clear();
            _scan_enabled = false;

            if (fallout::hwSdl::gpu::enabled()) {
                ck_debug_overlay_set_gpu_visible(false);
            }
        }
    }

    void render(fallout::Rect *rect) {
        if (!_enabled || fallout::hwSdl::gpu::enabled()) return;

        ck_debug_overlay_persistent_hexes(rect);
        mode_main();

        if (_needs_refresh) {
            _needs_refresh = false;
            fallout::tileWindowRefresh();
        }
        // mode_palette();
    }
}
} // namespace ck::debug

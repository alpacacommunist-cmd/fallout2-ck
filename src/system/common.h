#pragma once

#include <SDL.h>

namespace ck::system::common {
SDL_Color palette_index_to_sdl(unsigned char index, Uint8 alpha = 220);
}

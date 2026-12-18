#pragma once

#include <SDL.h>

namespace ck::system::common {
bool gpu_enabled();
int screen_width();
int screen_height();

std::string language();
SDL_Color palette_index_to_sdl(unsigned char index, Uint8 alpha = 220);
} // namespace ck::system::common

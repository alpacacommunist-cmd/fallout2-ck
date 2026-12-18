#include "system/common.h"

#include "fallout2-ce/settings.h"
#include "experimental/hw_sdl/gpu.h"

namespace fallout {
unsigned char* directDrawGetPalette();
}

namespace ck::system::common {
bool gpu_enabled() {
  return fallout::hwSdl::gpu::enabled();
}

std::string language() {
  return fallout::settings.system.language;
}

SDL_Color palette_index_to_sdl(unsigned char index, Uint8 alpha) {
  const unsigned char* pal = fallout::directDrawGetPalette();
  const unsigned char r6 = pal[index * 3 + 0];
  const unsigned char g6 = pal[index * 3 + 1];
  const unsigned char b6 = pal[index * 3 + 2];

  return SDL_Color{static_cast<Uint8>((r6 << 2) | (r6 >> 4)), static_cast<Uint8>((g6 << 2) | (g6 >> 4)),
                   static_cast<Uint8>((b6 << 2) | (b6 >> 4)), alpha};
}
} // namespace ck::system::common

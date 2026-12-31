/* SurfacePixels.hpp - SurfacePixels: the pixels of a surface, as its GPU copy needs them. No original counterpart. */
#pragma once

#include <stdint.h>

namespace engine::gfxengine::opengl {

struct SurfacePixels {
    uint8_t *bits;
    uint32_t width, height, pitch;
    uint32_t greenMask, alphaMask;
};

} // namespace engine::gfxengine::opengl

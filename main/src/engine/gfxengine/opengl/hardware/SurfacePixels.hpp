/* SurfacePixels.hpp - SurfacePixels: the pixels of a surface, as its GPU copy needs them. No original counterpart. */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_HARDWARE_SURFACEPIXELS_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_HARDWARE_SURFACEPIXELS_HPP

#include <stdint.h>

namespace engine::gfxengine::opengl {

struct SurfacePixels {
    uint8_t *bits;
    uint32_t width, height, pitch;
    uint32_t greenMask, alphaMask;
};

} // namespace engine::gfxengine::opengl

#endif

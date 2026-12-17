/*
 * DdsdFlags.hpp - the DDSURFACEDESC dwFlags bits (DDSD_* of ddraw.h) that the surface creation 0x18C04450 sets.
 * The names carry a k prefix so that they do not clash with the macros of ddraw.h.
 */
#ifndef S4R_ENGINE_GFXENGINE_DDSDFLAGS_HPP
#define S4R_ENGINE_GFXENGINE_DDSDFLAGS_HPP

#include <stdint.h>

namespace engine::gfxengine {

enum DdsdFlags : uint32_t {
    kDdsdCaps = 0x1,
    kDdsdHeight = 0x2,
    kDdsdWidth = 0x4,
    kDdsdBackBufferCount = 0x20,
    kDdsdPixelFormat = 0x1000,
};

} // namespace engine::gfxengine

#endif

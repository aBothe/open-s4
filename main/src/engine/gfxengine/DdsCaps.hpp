/*
 * DdsCaps.hpp - the DDSCAPS dwCaps bits (DDSCAPS_* of ddraw.h) that the surface creation 0x18C04450 sets.
 * The names carry a k prefix so that they do not clash with the macros of ddraw.h.
 */
#ifndef S4R_ENGINE_GFXENGINE_DDSCAPS_HPP
#define S4R_ENGINE_GFXENGINE_DDSCAPS_HPP

#include <stdint.h>

namespace engine::gfxengine {

enum DdsCaps : uint32_t {
    kDdscapsBackBuffer = 0x4,
    kDdscapsComplex = 0x8,
    kDdscapsFlip = 0x10,
    kDdscapsOffscreenPlain = 0x40,
    kDdscapsPrimarySurface = 0x200,
    kDdscapsSystemMemory = 0x800,
    kDdscapsTexture = 0x1000,
    kDdscaps3DDevice = 0x2000,
    kDdscapsVideoMemory = 0x4000,
};

} // namespace engine::gfxengine

#endif

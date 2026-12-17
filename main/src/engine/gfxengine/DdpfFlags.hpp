/*
 * DdpfFlags.hpp - the DDPIXELFORMAT dwFlags bits (DDPF_* of ddraw.h) that the surface creation 0x18C04450 sets.
 * The names carry a k prefix so that they do not clash with the macros of ddraw.h.
 */
#ifndef S4R_ENGINE_GFXENGINE_DDPFFLAGS_HPP
#define S4R_ENGINE_GFXENGINE_DDPFFLAGS_HPP

#include <stdint.h>

namespace engine::gfxengine {

enum DdpfFlags : uint32_t {
    kDdpfAlphaPixels = 0x1,
    kDdpfRgb = 0x40,
};

} // namespace engine::gfxengine

#endif

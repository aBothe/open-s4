/*
 * Grid.hpp - the landscape grid parameters of GfxEngine.dll: the software triangle routine clips against them.
 */
#ifndef S4R_ENGINE_GFXENGINE_LANDSCAPE_GRID_HPP
#define S4R_ENGINE_GFXENGINE_LANDSCAPE_GRID_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::landscape {

class Grid {
public:
    /* 0x18C2E89A: cdecl; stores mode, the two sizes (minus one, as float) and flags */
    static void Set(uint32_t mode, int32_t columnsPlusOne, int32_t rowsPlusOne, uint32_t flags);

    static uint32_t &Mode() { return GAME_VAR(uint32_t, 0x18C3A72C); }
    static uint32_t &Flags() { return GAME_VAR(uint32_t, 0x18C3A730); }
    static float &Width() { return GAME_VAR(float, 0x18C3A734); }
    static float &Height() { return GAME_VAR(float, 0x18C3A738); }
};

} // namespace engine::gfxengine::landscape

#endif

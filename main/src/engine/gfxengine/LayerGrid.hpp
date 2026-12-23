/*
 * LayerGrid.hpp - the map size and cell array as the ground functions of GfxEngine.dll keep them (0x18C3B398 to
 * 0x18C3B6BC, read by 0x18C02070, 0x18C02590 and their neighbours). The class name is by job.
 */
#ifndef S4R_ENGINE_GFXENGINE_LAYERGRID_HPP
#define S4R_ENGINE_GFXENGINE_LAYERGRID_HPP

#include "msvc6.h"

namespace engine::gfxengine {

class LayerGrid {
public:
    /* 0x18C02050 (cdecl, two stack arguments): stores the map size, the cell array and the cell count (size squared) */
    static void Set(int32_t mapSize, void *cells);

    static int32_t &MapSize() { return GAME_VAR(int32_t, 0x18C3B6B4); }
    static void *&Cells() { return GAME_VAR(void *, 0x18C3B6BC); }
    static uint32_t &CellCount() { return GAME_VAR(uint32_t, 0x18C3B398); }
};

} /* namespace engine::gfxengine */

#endif

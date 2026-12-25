/*
 * RowMaxHeights.hpp - one byte per map row at 0x18C76790: the largest byte 0 (the height) of the row's cells. The
 * landscape and camera draws add a fifth of it to the row; UpdateWorldPosition raises it for a changed cell.
 */
#ifndef S4R_ENGINE_GFXENGINE_ROWMAXHEIGHTS_HPP
#define S4R_ENGINE_GFXENGINE_ROWMAXHEIGHTS_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

class RowMaxHeights {
public:
    static uint8_t *Table() { return &GAME_VAR(uint8_t, GFX_ADDR(S4R_rowMaxHeights)); }

    /* 0x18C2C1F0 (cdecl, two stack arguments): fills the table from the cells (4 bytes each, mapSize per row) */
    static void Build(const uint8_t *cells, int32_t mapSize);
};

} /* namespace engine::gfxengine */

#endif

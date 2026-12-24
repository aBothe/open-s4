/*
 * CellFlagTable.cpp - 0x18C15CA0 (rebuilt).
 */
#include "s4.h"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/CellFlagTable.hpp"

namespace engine::gfxengine {

uint32_t CellFlagTable::FlagOfCell(const uint8_t *cell)
{
    const uint32_t b3 = cell[3];
    const uint32_t flag = GAME_VAR(uint32_t, kFlagAddress);
    /* edx = (b3 & 7) + flag * 128; index = ((b3 >> 3) & 7) + edx * 8 */
    const uint32_t column = b3 & 7u;
    const uint32_t row = (b3 >> 3) & 7u;
    const uint32_t index = row + (column + (flag << 7)) * 8u;
    return GAME_VAR(uint32_t, kTableAddress + index * kEntryBytes) & 0xFFu;
}

uint32_t CC_CDECL S4R_CellFlagTable_FlagOfCell(const uint8_t *cell)
{
    return CellFlagTable::FlagOfCell(cell);
}

} // namespace engine::gfxengine

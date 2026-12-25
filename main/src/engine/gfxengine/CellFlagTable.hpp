/*
 * CellFlagTable.hpp - lookup of the 8-byte entries at 0x18C793DC, indexed by a cell's byte 3 and the flag 0x18CA11F8.
 *
 * GUESS: the class name comes from its use (a byte of the entry is read per cell); the table has no owner in the sources yet.
 * Index = ((b3 >> 3) & 7) + 8 * ((b3 & 7) + 128 * flag), where flag is the dword at 0x18CA11F8 (0..15).
 */
#ifndef S4R_ENGINE_GFXENGINE_CELLFLAGTABLE_HPP
#define S4R_ENGINE_GFXENGINE_CELLFLAGTABLE_HPP

#include <stdint.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

class CellFlagTable {
public:
    /* the global table and its flag (the original addresses) */
    static inline const uint32_t kTableAddress = (GFX_ADDR(S4R_landscapeColours) + 0x2844);
    static inline const uint32_t kFlagAddress = (GFX_ADDR(S4R_landscapeState) + 0x30);
    static constexpr uint32_t kEntryBytes = 8;

    /* 0x18CA11F8: the flag (0..15) that selects the table block */
    static uint32_t &Flag() { return GAME_VAR(uint32_t, kFlagAddress); }
    /* the dword of the table at kTableAddress + index * kEntryBytes (the low byte is the flag of the cell) */
    static uint32_t &EntryWord(uint32_t offset) { return GAME_VAR(uint32_t, kTableAddress + offset); }

    /* 0x18C15CA0 (cdecl, ret 0): the low byte of the entry for the cell whose byte 3 is cell[3]; the cell pointer is the first argument */
    static uint32_t FlagOfCell(const uint8_t *cell);
};

/* hook entry of 0x18C15CA0 (cdecl) */
uint32_t CC_CDECL S4R_CellFlagTable_FlagOfCell(const uint8_t *cell);

} // namespace engine::gfxengine

#endif

/**
 * @file CDecoObjects.cpp
 * @brief CDecoObjects (our name, no RTTI; the deco object manager at 0x682A38): the pool's alloc and free thunks
 * @details
 *   The manager holds the deco objects' `util::BlockPool` first, and a saved flag byte at +0x1C. `AllocBlock` (0x40DCD0, cdecl,
 *   size; ret 0) and `FreeBlock` (0x40DD40, cdecl, block; ret 0) are `util::BlockPool::AllocBlock/FreeBlock` on that pool (the
 *   "Sizes mismatch." check, refill and debug mark; the debug unmark). The scalar deleting destructors of the tree, stone, plant,
 *   mushroom, hive and shadow herb objects call `FreeBlock`.
 *   The cell functions `SetCellMarks` (0x40FC10), `UpdateCell` (0x40FCC0, the landscape tick) and `RemoveAt` (0x40E9A0, the
 *   mushroom farmer) are called through the class and still original (names are guesses). The gardener, mushroom farmer, landscape
 *   tick and the deco save write read the object only through `CDecoObjects::Instance()`.
 *   Checked: checkrets 0 mismatches; seed traces on Romans 1 and the dark test map identical with the two hooks skipped and with the
 *   baselines (`AllocBlock` ran 239 times on Romans 1); a random map exits normally. Not reached: `FreeBlock`, the three cell
 *   functions' call sites and the deco save.
 */

#include "game/CDecoObjects.hpp"

void CC_CDECL S4R_CDecoObjects_FreeBlock(void *block) { game::simulation::CDecoObjects::FreeBlock(block); }
void *CC_CDECL S4R_CDecoObjects_AllocBlock(int size) { return game::simulation::CDecoObjects::AllocBlock(size); }

namespace {
/* the count of dwords that 0x40E100 zeroes (rep stosd with ecx = 0x2583) */
constexpr unsigned kClearedCellDwords = 0x2583;
}

/* 0x40E100 (thiscall, no arguments; ret 0): the cell arrays from +0x20 are zeroed */
void game::simulation::CDecoObjects::ClearCells()
{
    uint32_t *cells = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x20);
    for (unsigned i = 0; i < kClearedCellDwords; ++i)
        cells[i] = 0;
}

void CC_THISCALL S4R_CDecoObjects_ClearCells(game::simulation::CDecoObjects *self)
{
    self->ClearCells();
    S4R_NO_TAIL_JUMP();
}

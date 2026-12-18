/**
 * @file CDecoObjects.cpp
 * @brief CDecoObjects (guess: no RTTI; the deco object manager at 0x682A38): the hook thunks of the pool's alloc 0x40DCD0 and free 0x40DD40
 * @details
 *   Both are util::BlockPool::AllocBlock / FreeBlock on the manager's pool (the "Sizes mismatch." check, refill and debug mark; the debug unmark); see util/BlockPool.hpp.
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

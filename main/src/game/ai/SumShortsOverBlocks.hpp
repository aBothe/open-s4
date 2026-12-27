/* game/ai/SumShortsOverBlocks.hpp - 0x5092A0 (SumShortsOverBlocks.cpp): cdecl, four stack arguments (player, y, x, out), plain
 * ret. The name is a guess. */
#pragma once

#include "msvc6.h"

namespace game::ai {

/* 0x5092A0 (cdecl, four stack arguments; plain ret): over the 5 by 5 blocks around (x >> 4, y >> 4) of the 64-wide grid: out[0] =
 * the sum of the words of the table 0x820324 at team + 9 * cell, out[1] = the sum of (the word at 9 * cell minus the first word).
 * team is the dword at 0x8076DC + 4 * player; the cell is cellX * 64 + cellY, only for the blocks with both coordinates below 0x40. */
void CC_CDECL S4R_SumShortsOverBlocks_5092A0(int32_t player, int32_t y, int32_t x, uint32_t *out);

} // namespace game::ai

/* game/RangeConstants.hpp - 0x454900 (RangeConstants.cpp): cdecl, no arguments, ret 0. The original is a jmp to 0x454910 (the
 * body); the hook replaces the jmp and stores the three constants of that body. Owner: none (globals of the game's
 * start-up table, listed at 0x6252F8). */
#pragma once

#include "msvc6.h"

void CC_CDECL S4R_StoreRangeConstants_454900(void); /* 0x454900 (jmp to 0x454910); ret 0 */

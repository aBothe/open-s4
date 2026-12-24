/* game/CellOffsetTable.hpp - the spiral of the cell offsets of S4_Main.exe, used by the ferry search (CFerrySearch::Find),
   the settlers' report (CSettlers::Report) and the other scans. The steps are pairs of signed bytes, 4 bytes per step: the
   byte at p[-1] pairs with x, the byte at p[0] with y. */
#ifndef S4R_GAME_CELLOFFSETTABLE_HPP
#define S4R_GAME_CELLOFFSETTABLE_HPP

#include "msvc6.h"

namespace game {

struct CellOffsetTable {
    /* 0x66E6ED: the first step of the table (dx at -1, dy at 0); the steps follow at 4 bytes each */
    static const int8_t *Steps() { return reinterpret_cast<const int8_t *>(0x0066E6ED); }
    /* 0x66E5C6: the number of steps after the first one (the ferry scan is inclusive: 0..count) */
    static uint16_t &StepCount() { return GAME_VAR(uint16_t, 0x0066E5C6); }
};

}

#endif

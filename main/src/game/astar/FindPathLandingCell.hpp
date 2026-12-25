/* game/astar/FindPathLandingCell.hpp - the path search followed by a scan of the cells around the path's first cell (0x467AA0,
   cdecl, three arguments: the start and the goal as packed positions, the output of four dwords; plain ret; returns 1 or 0).
   The name is a guess from the code: no caller names it. Namespace game::astar. */
#ifndef S4R_GAME_ASTAR_FINDPATHLANDINGCELL_HPP
#define S4R_GAME_ASTAR_FINDPATHLANDINGCELL_HPP

#include "msvc6.h"

namespace game::astar {
/* 0x467AA0: clears the four dwords of the output, runs AStarTiling::FindPath (0x518730, mode 0x300, a 0x58-byte result; a result
   of 0 or less returns 0), then takes the result's first dword as the packed position (x low word, y high word). The 19 shape
   offsets (dwords at 0x681E58) are added to the cell index (y * width + x, width at 0x6829A8); the first whose shape word (0xA094C8)
   masked with 0xC300 equals 0xC000 gives a step (signed bytes at 0x5F8130 + 4 * index). Returns 0 when the stepped x is negative.
   Then the 54 ring steps (signed bytes at 0x5F81C4 + 4 * i, x then y) are tried: the cell (ex, ey) must be on the map (both
   unsigned below the width) and its flag byte (0x681CF0, bit 0) clear. The output is {x + stepX, y + stepY, ex, ey}. */
int FindPathLandingCell(unsigned start, unsigned goal, int32_t *out);
}

/* the hook entry (cdecl, three arguments; plain ret) */
int CC_CDECL S4R_FindPathLandingCell(unsigned start, unsigned goal, int32_t *out); /* 0x467AA0 */

#endif

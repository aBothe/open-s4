/**
 * @file AStarTilingPathCost.cpp
 * @brief FindPathCost (0x509650, cdecl, three arguments; namespace game::astar): the FindPath wrapper that returns the path value.
 */
#include "game/astar/PathResult.hpp"
#include "msvc6.h"
#include "game/astar/AStarTiling.hpp"

namespace game::astar {

/* 0x509650 (cdecl, three arguments; ret 0): FindPathCost. The original ORs the first argument with 0x2C000600, passes the start
   (the third argument) and the goal (the second) to AStarTiling::FindPath (0x518730, hooked) with a 0x58-byte result, and returns
   0 when FindPath fails. Otherwise it returns the result's dword at +4 when that is positive, and 0 when it is not. */
int FindPathCost(unsigned mode, unsigned goal, unsigned start)
{
    PathResult result;
    const int found = AStarTiling::FindPath(static_cast<game::map::MapPosition>(start), static_cast<game::map::MapPosition>(goal),
                                            reinterpret_cast<uint8_t *>(&result), mode | 0x2C000600u);
    if (found == 0)
        return 0;
    const int32_t value = result.cost;
    return value > 0 ? value : 0;
}

} /* namespace game::astar */

int CC_CDECL S4R_FindPathCost(unsigned mode, unsigned goal, unsigned start)
{
    const int result = game::astar::FindPathCost(mode, goal, start);
    S4R_NO_TAIL_JUMP();
    return result;
}

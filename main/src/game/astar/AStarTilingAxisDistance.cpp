/**
 * @file AStarTilingAxisDistance.cpp
 * @brief AxisDistance (0x51BCA0, fastcall, two arguments; namespace game::astar): the axis helper of the hex neighbour walk.
 */
#include "s4.h"
#include "game/astar/AStarTiling.hpp"

namespace game::astar {

/* 0x51BCA0 (fastcall, a in ecx and b in edx; ret 0): AxisDistance. The original takes the absolute values of a and b, then returns
   their sum when the signs differ (a ^ b negative), and their maximum when the signs match. */
int AxisDistance(int a, int b)
{
    const int absA = a < 0 ? -a : a;
    const int absB = b < 0 ? -b : b;
    if ((a ^ b) < 0)
        return absA + absB;
    return absA < absB ? absB : absA;
}

} /* namespace game::astar */

int CC_FASTCALL S4R_AxisDistance(int a, int b)
{
    const int result = game::astar::AxisDistance(a, b);
    S4R_NO_TAIL_JUMP();
    return result;
}

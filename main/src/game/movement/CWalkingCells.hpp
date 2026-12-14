/* game/movement/CWalkingCells.hpp - the influence of the walkers on the cells (own helper, no original class) */
#ifndef S4R_CWALKINGCELLS_HPP
#define S4R_CWALKINGCELLS_HPP

#include "msvc6.h"

/* CWalkingCells.cpp */

namespace game {
namespace movement {

/* The influence table at 0x820324: nine shorts per cell (cell = x + 64 * y). Entry 0 of a cell takes every
   change; entry `group` of the cell takes it too (the group's value is from the table at 0x8076DC). The class
   name is a guess: the original has no such class. */
class CWalkingCells {
public:
    /* 0x51BE00 (cdecl): the centre cell gets a weight (the delta, times 8 when the delta is 2 or more in
       size); the eight neighbours get the delta itself. The original has no bounds test for y. */
    static void Add(int x, int y, int group, int delta);

    /* 0x51CA50 (cdecl, four arguments: x, y, radius, group; ret 0): true when a block near (x, y) (the blocks of
       game::map::BlockList::Collect within the radius) holds walkers of another group: the block's total (entry 0) is
       larger than its entry for the group's value (0x8076DC). */
    static bool HasOtherGroupNear(int x, int y, int radius, int group);
};

}
}

void CC_CDECL S4R_CWalkingCells_Add(int x, int y, int group, int delta);
bool CC_CDECL S4R_CWalkingCells_HasOtherGroupNear(int x, int y, int radius, int group);

#endif

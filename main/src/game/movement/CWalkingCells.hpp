/* game/movement/CWalkingCells.hpp - the influence of the walkers on the cells (own helper, no original class) */
#ifndef S4R_CWALKINGCELLS_HPP
#define S4R_CWALKINGCELLS_HPP

#include "game/map/CTilingState.hpp"
#include "msvc6.h"

/* CWalkingCells.cpp */

namespace game {
namespace movement {

/* The influence table (0x820324 in the original): nine shorts per cell (cell = x + 64 * y). Entry 0 of a cell takes every
   change; entry `group` of the cell takes it too (the group's value is from the table at 0x8076DC). The class
   name is a guess: the original has no such class. */
class CWalkingCells {
public:
    static constexpr uint32_t kWordCount = 0x4A40;
    /* the block that Reset clears (0x81FEA4 to 0x8327A4): 0x480 bytes that a negative y reaches into, then the table */
    static uint32_t *Words() { static uint32_t words[kWordCount]{}; return words; }
    /* the influence table (0x820324) */
    static int16_t *Table() { return reinterpret_cast<int16_t *>(Words() + 0x120); }
    /* 0x51BE00 (cdecl): the centre cell gets a weight (the delta, times 8 when the delta is 2 or more in
       size); the eight neighbours get the delta itself. The original has no bounds test for y. */
    static void Add(int x, int y, int group, int delta);

    /* 0x51CA50 (cdecl, four arguments: x, y, radius, group; ret 0): true when a block near (x, y) (the blocks of
       game::map::BlockList::Collect within the radius) holds walkers of another group: the block's total (entry 0) is
       larger than its entry for the group's value (0x8076DC). */
    static bool HasOtherGroupNear(int x, int y, int radius, int group);
    /* 0x51BDD0 (cdecl, no arguments; ret 0; eax = 0): clears the 0x4A40 dwords from 0x81FEA4 and sets the dword at 0x8327A4 to 1 */
    static uint32_t Reset();
    /* 0x51BDF0 (cdecl, no arguments; plain ret): clears the dword at 0x8327A4, the flag that Reset sets to 1 */
    static void ClearResetFlag();
    /* the flag at 0x8327A4: Reset sets it to 1, ClearResetFlag to 0 (its reader is not known) */
    static uint32_t &ResetFlag() { return ::game::map::CTilingState::Instance().walkingCellsResetFlag; }
};

}
}

void CC_CDECL S4R_CWalkingCells_Add(int x, int y, int group, int delta);
bool CC_CDECL S4R_CWalkingCells_HasOtherGroupNear(int x, int y, int radius, int group);

uint32_t CC_CDECL S4R_CWalkingCells_Reset(); /* 0x51BDD0 (cdecl; ret 0; eax = 0) */
void CC_CDECL S4R_CWalkingCells_ClearResetFlag(); /* 0x51BDF0 (cdecl; plain ret) */

#endif

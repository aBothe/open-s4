/**
 * @file CWalkingCells.cpp
 * @brief CWalkingCells (guess, no original class)
 * @details
 *   the influence of the walkers on the cells, 0x51BE00: nine shorts per cell at 0x820324, the centre cell gets the delta times 8 (or the delta itself when it is below 2 in size), the eight neighbours the delta; the group value from the table at 0x8076DC. The original has no y bounds test (kept). Checked with the registry (see CWalking.cpp).
 *   `CWalkingCells::HasOtherGroupNear` (0x51CA50, cdecl: x, y, radius, group): true when a block of `BlockList::Collect` within the
 *   radius holds walkers of another group, i.e. the block's total (entry 0 of the nine shorts at 0x820324) is larger than its entry
 *   for the group's value (0x8076DC). The name is a guess from the use. Checked: checkrets 0 mismatches; the romans1 seed trace is
 *   identical on every compared line with the hook left out (the line count varies between runs; the gate compares the common part).
 *   random-map.ps1 runs through. Not logged in a test run. Its caller 0x45F320 (`FindRivalTarget`, see CTowerSoldier.cpp) is rebuilt.
 */

/* CWalkingCells.cpp - CWalkingCells (CWalkingCells.hpp): 0x51BE00 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/movement/CWalkingCells.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/map/BlockList.hpp"
#include "game/CPlayerManager.hpp"

namespace game {
namespace movement {


/* one cell: entry 0 and the entry of the group */
static void AddToCell(int cell, int group, int value)
{
    WalkTables::CellShorts()[cell * 9] = (int16_t)(WalkTables::CellShorts()[cell * 9] + value);
    WalkTables::CellShorts()[group + cell * 9] = (int16_t)(WalkTables::CellShorts()[group + cell * 9] + value);
}

/* 0x51BE00 */
void CWalkingCells::Add(int x, int y, int group, int delta)
{
    int g = game::CPlayerManager::Team(group);
    int absDelta = delta < 0 ? -delta : delta;
    int centre = absDelta < 2 ? delta : delta * 8;
    int base = x + y * 0x40;
    int d = (int16_t)delta;

    AddToCell(base, g, centre);
    AddToCell(base - 0x40, g, d); /* (x, y - 1) */
    AddToCell(base + 0x40, g, d); /* (x, y + 1) */
    if (x > 0) {
        AddToCell(base - 0x40 - 1, g, d);
        AddToCell(base - 1, g, d);
        AddToCell(base + 0x40 - 1, g, d);
    }
    if (x < 0x3F) {
        AddToCell(base - 0x40 + 1, g, d);
        AddToCell(base + 1, g, d);
        AddToCell(base + 0x40 + 1, g, d);
    }
}

/* 0x51CA50 (cdecl; ret 0): see the header. The blocks come from BlockList::Collect; the group's value (from 0x8076DC)
   is the index of the second entry of each block (nine shorts per block, the block index is x + 64 * y). */
bool CWalkingCells::HasOtherGroupNear(int x, int y, int radius, int group)
{
    const int value = game::CPlayerManager::Team(group);
    game::map::BlockList blocks;
    blocks.Collect(x, y, radius);
    for (uint32_t i = 0; i < blocks.count; ++i) {
        const int cell = blocks.cells[i].x + blocks.cells[i].y * 0x40;
        const int total = static_cast<uint16_t>(WalkTables::CellShorts()[cell * 9]);
        const int own = static_cast<uint16_t>(WalkTables::CellShorts()[cell * 9 + value]);
        if (total - own > 0)
            return true;
    }
    return false;
}

}
}

/* hook entry: 0x51CA50 (see HasOtherGroupNear) */
bool CC_CDECL S4R_CWalkingCells_HasOtherGroupNear(int x, int y, int radius, int group)
{
    const bool result = game::movement::CWalkingCells::HasOtherGroupNear(x, y, radius, group);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_CDECL S4R_CWalkingCells_Add(int x, int y, int group, int delta) { game::movement::CWalkingCells::Add(x, y, group, delta); }

/* 0x51BDD0 (cdecl, no arguments; ret 0; eax = 0): clears the 0x4A40 dwords from 0x81FEA4 (up to 0x8327A4) and sets the dword at
   0x8327A4 to 1 */
uint32_t game::movement::CWalkingCells::Reset()
{
    uint32_t *const words = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(EXE_ADDRESS(0x0081FEA4u)));
    for (uint32_t i = 0; i < 0x4A40u; ++i)
        words[i] = 0;
    ResetFlag() = 1;
    return 0;
}

uint32_t CC_CDECL S4R_CWalkingCells_Reset()
{
    const uint32_t result = game::movement::CWalkingCells::Reset();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x51BDF0 (cdecl, no arguments; plain ret): the flag of 0x8327A4 is cleared (Reset sets it to 1) */
void game::movement::CWalkingCells::ClearResetFlag()
{
    ResetFlag() = 0;
}

void CC_CDECL S4R_CWalkingCells_ClearResetFlag()
{
    game::movement::CWalkingCells::ClearResetFlag();
    S4R_NO_TAIL_JUMP();
}

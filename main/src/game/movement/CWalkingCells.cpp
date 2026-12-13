/**
 * @file CWalkingCells.cpp
 * @brief CWalkingCells (guess, no original class)
 * @details
 *   the influence of the walkers on the cells, 0x51BE00: nine shorts per cell at 0x820324, the centre cell gets the delta times 8 (or the delta itself when it is below 2 in size), the eight neighbours the delta; the group value from the table at 0x8076DC. The original has no y bounds test (kept). Checked with the registry (see CWalking.cpp).
 */

/* CWalkingCells.cpp - CWalkingCells (CWalkingCells.hpp): 0x51BE00 */
#include "s4.h"
#include "game/movement/CWalkingCells.hpp"

namespace game {
namespace movement {

#define WALK_CELL_SHORTS ((int16_t *)0x00820324) /* nine shorts per cell */
#define WALK_GROUP_VALUE ((const int *)0x008076DC) /* the table by group (the value of the group) */

/* one cell: entry 0 and the entry of the group */
static void AddToCell(int cell, int group, int value)
{
    WALK_CELL_SHORTS[cell * 9] = (int16_t)(WALK_CELL_SHORTS[cell * 9] + value);
    WALK_CELL_SHORTS[group + cell * 9] = (int16_t)(WALK_CELL_SHORTS[group + cell * 9] + value);
}

/* 0x51BE00 */
void CWalkingCells::Add(int x, int y, int group, int delta)
{
    int g = WALK_GROUP_VALUE[group];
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

}
}

void CC_CDECL S4R_CWalkingCells_Add(int x, int y, int group, int delta) { game::movement::CWalkingCells::Add(x, y, group, delta); }

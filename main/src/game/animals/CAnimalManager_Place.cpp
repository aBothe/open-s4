/*
 * CAnimalManager_Place.cpp - the placement of the animals (CAnimalManager.hpp): the neighbour test 0x4177F0.
 * The initialiser 0x415340 is still original.
 */
#include "s4.h"
#include "game/animals/CAnimalManager.hpp"
#include "game/animals/AnimalSpots.hpp"

namespace game {
namespace animals {

/* 0x4177F0 (thiscall, three arguments): six neighbour offsets (dx, dy as ints at 0x5F7F68, the pairs eight bytes
   apart). The first neighbour whose cell is in the bounds and of the kind test ends the search. The bounds are
   the original's: y against cellsX, x against cellsY, both inclusive. */
bool CAnimalManager::HasNearCell(int test, int x, int y)
{
    const int *offsets = (const int *)0x005F7F68;
    for (int p = 0; p < 6; p++) {
        int dx = offsets[p * 2];
        int dy = offsets[p * 2 + 1];
        int cx = x + dx;
        int cy = y + dy;
        if (cy >= 0 && cy <= cellsX && cx >= 0 && cx <= cellsY && MatchesCell(test, cx, cy))
            return true;
    }
    return false;
}

}
}

/* the hook entry (thiscall, three arguments) */
bool CC_THISCALL S4R_CAnimalManager_HasNearCell(game::animals::CAnimalManager *self, int test, int x, int y)
{
    return self->HasNearCell(test, x, y);
}

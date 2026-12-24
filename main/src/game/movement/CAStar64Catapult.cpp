/*
 * game/astar/CAStar64Catapult.cpp - the Catapult class of the window path search (see CAStar64Catapult.hpp).
 */
#include "game/movement/WalkTables.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/movement/CAStar64Catapult.hpp"

namespace game::movement {

/* the word class of each map cell (0x68299C) */
static uint16_t *CatapultCellWords()
{
    return *reinterpret_cast<uint16_t **>(0x0068299C);
}

/* the seven neighbour offsets of the step cost (0x681E58, dwords; filled at run time) */
static const int *CatapultOffsets()
{
    return game::movement::WalkTables::RingOffsets();
}

/* 0x518700 (cdecl, no arguments): the object at 0x81FE04 gets this class's vtable */
void CAStar64Catapult::Construct()
{
    new (&game::movement::CAStar64Catapult::Instance()) CAStar64Catapult();
}

/* 0x519E80 (thiscall, no arguments; ret 0): the callbacks of Catapult; returns true */
bool CAStar64Catapult::Setup()
{
    Passable() = &CAStar64Catapult::CellPassable;
    Cost() = &CAStar64Catapult::CellCost;
    return true;
}

/* 0x519EA0 (fastcall, cell in ecx; ret 0): the word class minus one is below 0xBFFF (unsigned) */
int CAStar64Catapult::CellPassable(unsigned cell)
{
    uint32_t value = static_cast<uint32_t>(CatapultCellWords()[cell]) - 1;
    return value < 0xBFFF ? 1 : 0;
}

/* 0x519EC0 (fastcall, cell in ecx, dir in edx; ret 0): 0x10 for the directions 7 and up or when no neighbour counts; otherwise
   a base from the count of neighbours with a cost word of 1 to 7 (0x30 for three or more, else count * 8 + 0x18), plus 0x10
   for the directions below 5 */
int CAStar64Catapult::CellCost(unsigned cell, unsigned dir)
{
    if (dir >= 7)
        return 0x10;
    int count = 0;
    for (int i = 0; i < 7; i++) {
        unsigned neighbour = cell + static_cast<unsigned>(CatapultOffsets()[i]);
        uint32_t value = static_cast<uint32_t>(::game::map::Landscape::Get().CellWords()[neighbour]) - 1;
        if (value <= 6)
            count++;
    }
    if (count <= 0)
        return 0x10;
    int base = count >= 3 ? 0x30 : count * 8 + 0x18;
    return dir >= 5 ? base : base + 0x10;
}

}

void CC_CDECL S4R_CAStar64Catapult_Construct() { game::movement::CAStar64Catapult::Construct(); }
bool CC_THISCALL S4R_CAStar64Catapult_Setup(game::movement::CAStar64Catapult *self) { return self->CAStar64Catapult::Setup(); }
int CC_FASTCALL S4R_CAStar64Catapult_CellPassable(unsigned cell) { return game::movement::CAStar64Catapult::CellPassable(cell); }
int CC_FASTCALL S4R_CAStar64Catapult_CellCost(unsigned cell, unsigned dir) { return game::movement::CAStar64Catapult::CellCost(cell, dir); }

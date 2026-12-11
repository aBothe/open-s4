/*
 * game/movement/astar/CAStar64Normal.cpp - the Normal class of the window path search (see CAStar64Normal.hpp).
 */
#include "s4.h"
#include "game/movement/astar/CAStar64Normal.hpp"

namespace game::movement {

/* 0x5186C0 (cdecl, no arguments; ret 0): the object at 0x81FE00 gets this class's vtable */
void CAStar64Normal::Construct()
{
    new (reinterpret_cast<void *>(0x0081FE00)) CAStar64Normal();
}

/* 0x519C80 (thiscall, no arguments; ret 0): the callbacks of Normal; returns true */
bool CAStar64Normal::Setup()
{
    Passable() = &CAStar64Normal::CellPassable;
    Cost() = &CAStar64Normal::CellCost;
    return true;
}

/* 0x519CA0 (fastcall, cell in ecx; ret 0): not blocked when bit 0 of the blocked byte is clear */
int CAStar64Normal::CellPassable(unsigned cell)
{
    uint8_t blocked = BlockedBytes()[cell];
    return (~blocked & 1) != 0;
}

/* 0x519CB0 (fastcall, cell in ecx, dir in edx; ret 0): the step cost with the level bits masked by 5 and or-ed with 2 */
int CAStar64Normal::CellCost(unsigned cell, unsigned dir)
{
    return StepCost(cell, dir, 5, 2);
}

}

void CC_CDECL S4R_CAStar64Normal_Construct() { game::movement::CAStar64Normal::Construct(); }
bool CC_THISCALL S4R_CAStar64Normal_Setup(game::movement::CAStar64Normal *self) { return self->CAStar64Normal::Setup(); }
int CC_FASTCALL S4R_CAStar64Normal_CellPassable(unsigned cell) { return game::movement::CAStar64Normal::CellPassable(cell); }
int CC_FASTCALL S4R_CAStar64Normal_CellCost(unsigned cell, unsigned dir) { return game::movement::CAStar64Normal::CellCost(cell, dir); }

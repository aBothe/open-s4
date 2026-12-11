/*
 * game/movement/astar/CAStar64Ship.cpp - the Ship class of the window path search (see CAStar64Ship.hpp).
 */
#include "s4.h"
#include "game/movement/astar/CAStar64Ship.hpp"

namespace game::movement {

/* the ship word of each map cell (0xA094C8, one word per cell; the low byte is the step-cost nibble) */
static const uint8_t *ShipCellBytes()
{
    return *reinterpret_cast<const uint8_t **>(0x00A094C8);
}

/* 0x518720 (cdecl, no arguments): the object at 0x8079D8 gets this class's vtable */
void CAStar64Ship::Construct()
{
    new (reinterpret_cast<void *>(0x008079D8)) CAStar64Ship();
}

/* 0x519F20 (thiscall, no arguments; ret 0): the callbacks of Ship; returns true */
bool CAStar64Ship::Setup()
{
    Passable() = &CAStar64Ship::CellPassable;
    Cost() = &CAStar64Ship::CellCost;
    return true;
}

/* 0x519F40 (fastcall, cell in ecx; ret 0): the word of the cell has the bits 0xC300 equal to 0xC000 */
int CAStar64Ship::CellPassable(unsigned cell)
{
    uint16_t word = reinterpret_cast<const uint16_t *>(ShipCellBytes())[cell];
    return (word & 0xC300) == 0xC000;
}

/* 0x519F60 (fastcall, cell in ecx, dir in edx; ret 0): 4 << (the low nibble of the cell's byte), shifted right by 1 for the
   directions 7 and up, plus 0x10 */
int CAStar64Ship::CellCost(unsigned cell, unsigned dir)
{
    uint8_t byte = ShipCellBytes()[cell * 2];
    uint32_t value = 4u << (byte & 0xF);
    value >>= (dir >= 7 ? 1 : 0);
    return static_cast<int>(value + 0x10);
}

}

void CC_CDECL S4R_CAStar64Ship_Construct() { game::movement::CAStar64Ship::Construct(); }
bool CC_THISCALL S4R_CAStar64Ship_Setup(game::movement::CAStar64Ship *self) { return self->CAStar64Ship::Setup(); }
int CC_FASTCALL S4R_CAStar64Ship_CellPassable(unsigned cell) { return game::movement::CAStar64Ship::CellPassable(cell); }
int CC_FASTCALL S4R_CAStar64Ship_CellCost(unsigned cell, unsigned dir) { return game::movement::CAStar64Ship::CellCost(cell, dir); }

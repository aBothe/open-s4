/* game/movement/CAStar64Ship.hpp - the Ship class of the window path search (RTTI CAStar64Ship, vtable 0x5F7CE4; the object at
   0x8079D8). Its setup (0x519F20) installs the passable test of the ship word (0x519F40: the word of the cell in 0xA094C8 has
   the bits 0xC300 equal to 0xC000) and the step cost (0x519F60: 4 shifted left by the low nibble of the cell's byte, shifted
   right once more for the directions 7 and up, plus 0x10). */
#ifndef S4R_CASTAR64SHIP_HPP
#define S4R_CASTAR64SHIP_HPP

#include "msvc6.h"
#include "game/astar/CAStar64.hpp"

namespace game::movement {

class CAStar64Ship : public game::astar::CAStar64 {
public:
    static CAStar64Ship &Instance() { return reinterpret_cast<CAStar64Ship &>(game::astar::WindowSearchState::Instance().ship); }
    /* 0x518720 (cdecl, no arguments): the constructor, which sets the object's vtable */
    static void Construct();

    /* 0x519F20 (thiscall, no arguments; ret 0): the setup; returns true */
    virtual bool Setup();
    /* 0x519F40 (fastcall, cell in ecx; ret 0) */
    static int CC_FASTCALL CellPassable(unsigned cell);
    /* 0x519F60 (fastcall, cell in ecx, dir in edx; ret 0) */
    static int CC_FASTCALL CellCost(unsigned cell, unsigned dir);
};

}

/* the hook entries */
void CC_CDECL S4R_CAStar64Ship_Construct();
bool CC_THISCALL S4R_CAStar64Ship_Setup(game::movement::CAStar64Ship *self);
int CC_FASTCALL S4R_CAStar64Ship_CellPassable(unsigned cell);
int CC_FASTCALL S4R_CAStar64Ship_CellCost(unsigned cell, unsigned dir);

#endif

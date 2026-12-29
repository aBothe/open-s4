/* game/movement/CAStar64Catapult.hpp - the Catapult class of the window path search (RTTI CAStar64Catapult, vtable 0x5F7CDC;
   the object at 0x81FE04). Its setup (0x519E80) installs the passable test of the word class (0x68299C, passable when the word
   minus one is below 0xBFFF) and the step cost (0x519EC0): the number of neighbours whose cost word is 1 to 7 decides the
   value, with the offsets of the neighbours in the table at 0x681E58. */
#ifndef S4R_CASTAR64CATAPULT_HPP
#define S4R_CASTAR64CATAPULT_HPP

#include "game/astar/PathSearchState.hpp"
#include "msvc6.h"
#include "game/astar/CAStar64.hpp"

namespace game::movement {

class CAStar64Catapult : public game::astar::CAStar64 {
public:
    static CAStar64Catapult &Instance()
    {
        static_assert(sizeof(CAStar64Catapult) == 4, "CAStar64Catapult size");
        return *reinterpret_cast<CAStar64Catapult *>(::game::astar::PathSearchState::Instance().catapult);
    }
    /* 0x518700 (cdecl, no arguments): the constructor, which sets the object's vtable */
    static void Construct();

    /* 0x519E80 (thiscall, no arguments; ret 0): the setup; returns true */
    virtual bool Setup();
    /* 0x519EA0 (fastcall, cell in ecx; ret 0) */
    static int CC_FASTCALL CellPassable(unsigned cell);
    /* 0x519EC0 (fastcall, cell in ecx, dir in edx; ret 0) */
    static int CC_FASTCALL CellCost(unsigned cell, unsigned dir);
};

}

/* the hook entries */
void CC_CDECL S4R_CAStar64Catapult_Construct();
bool CC_THISCALL S4R_CAStar64Catapult_Setup(game::movement::CAStar64Catapult *self);
int CC_FASTCALL S4R_CAStar64Catapult_CellPassable(unsigned cell);
int CC_FASTCALL S4R_CAStar64Catapult_CellCost(unsigned cell, unsigned dir);

#endif

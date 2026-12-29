/* game/movement/CAStar64Normal.hpp - the Normal class of the window path search (RTTI CAStar64Normal, vtable 0x5F7CCC; the
   object at 0x81FE00). Its setup (0x519C80) installs the blocked-bytes test (0x519CA0) and the step cost of the level bits
   (0x519CB0, StepCost with mask 5 and or 2). See CAStar64.hpp. */
#ifndef S4R_CASTAR64NORMAL_HPP
#define S4R_CASTAR64NORMAL_HPP

#include "game/astar/PathSearchState.hpp"
#include "msvc6.h"
#include "game/astar/CAStar64.hpp"

namespace game::movement {

class CAStar64Normal : public game::astar::CAStar64 {
public:
    /* the object (it holds only the vtable) */
    static CAStar64Normal &Instance()
    {
        static_assert(sizeof(CAStar64Normal) == 4, "CAStar64Normal size");
        return *reinterpret_cast<CAStar64Normal *>(::game::astar::PathSearchState::Instance().normal);
    }
    /* 0x5186C0 (cdecl, no arguments): the constructor, which sets the object's vtable */
    static void Construct();

    /* 0x519C80 (thiscall, no arguments; ret 0): the setup; returns true */
    virtual bool Setup();
    /* 0x519CA0 (fastcall, cell in ecx; ret 0): passable when the blocked byte of the cell has bit 0 clear */
    static int CC_FASTCALL CellPassable(unsigned cell);
    /* 0x519CB0 (fastcall, cell in ecx, dir in edx; ret 0): the step cost */
    static int CC_FASTCALL CellCost(unsigned cell, unsigned dir);
};

}

/* the hook entries */
void CC_CDECL S4R_CAStar64Normal_Construct();
bool CC_THISCALL S4R_CAStar64Normal_Setup(game::movement::CAStar64Normal *self);
int CC_FASTCALL S4R_CAStar64Normal_CellPassable(unsigned cell);
int CC_FASTCALL S4R_CAStar64Normal_CellCost(unsigned cell, unsigned dir);

#endif

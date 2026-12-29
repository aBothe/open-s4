/* game/movement/CAStar64Worker.hpp - the Worker class of the window path search (RTTI CAStar64Worker, vtable 0x5F7CD4; the
   object at 0x81FDF0). Its setup (0x519D50) takes the class value of the start cell (the record of the cell in the table
   at 0x681DFC) into 0x81FDF8 and returns whether that value is set; its callbacks are 0x519DB0 (passable when the cell's
   class in 0x9A4124 is at least 10 and the record has the same value) and 0x519DE0 (StepCost with mask 7). */
#ifndef S4R_CASTAR64WORKER_HPP
#define S4R_CASTAR64WORKER_HPP

#include "game/astar/PathSearchState.hpp"
#include "msvc6.h"
#include "game/astar/CAStar64.hpp"

namespace game::movement {

class CAStar64Worker : public game::astar::CAStar64 {
public:
    static CAStar64Worker &Instance()
    {
        static_assert(sizeof(CAStar64Worker) == 4, "CAStar64Worker size");
        return *reinterpret_cast<CAStar64Worker *>(::game::astar::PathSearchState::Instance().worker);
    }
    /* 0x5186E0 (cdecl, no arguments): the constructor, which sets the object's vtable */
    static void Construct();

    /* 0x519D50 (thiscall, no arguments; ret 0): the setup; returns whether the start cell's class value is nonzero */
    virtual bool Setup();
    /* 0x519DB0 (fastcall, cell in ecx; ret 0) */
    static int CC_FASTCALL CellPassable(unsigned cell);
    /* 0x519DE0 (fastcall, cell in ecx, dir in edx; ret 0) */
    static int CC_FASTCALL CellCost(unsigned cell, unsigned dir);

    /* 0x81FDF8: the class value of the start cell (set by the setup) */
    static uint32_t &ClassValue() { return ::game::astar::PathSearchState::Instance().workerClassValue; }
};

}

/* the hook entries */
void CC_CDECL S4R_CAStar64Worker_Construct();
bool CC_THISCALL S4R_CAStar64Worker_Setup(game::movement::CAStar64Worker *self);
int CC_FASTCALL S4R_CAStar64Worker_CellPassable(unsigned cell);
int CC_FASTCALL S4R_CAStar64Worker_CellCost(unsigned cell, unsigned dir);

#endif

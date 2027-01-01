/**
 * @file CWalkingNormal.cpp
 * @brief CWalkingNormal (0x5F93C8), CWalkingWorker (0x5F9414), CWalkingCatapult (0x5F9460), CWalkingShip (0x5F94AC)
 * @details
 *   `src/game/movement/CWalkingNormal.cpp`, `CWalkingWorker.cpp`, `CWalkingCatapult.cpp`, `CWalkingShip.cpp`
 *   the four constructors 0x524D90, 0x524E00, 0x524F00, 0x5253C0 through `CWalking::Init` (zeroes the 0xBC bytes after the vtable, stores the kind, id 1, the argument at +0x34 and the vtable). Their deleting destructors (0x524DD0, 0x524E50, 0x524F50, 0x525410) are rebuilt as `DeletingDestructor` (see the CWalking.cpp row; not reached by the romans1 run). Checked with the seed trace above. Kind overrides (slot 15 of each vtable, the vtables are 0x5F93C8 Normal, 0x5F9414 Worker, 0x5F9460 Catapult, 0x5F94AC Ship): Normal 0x524DC0 (0), Worker 0x524E40 (1), Catapult 0x524F40 (3), Ship 0x525400 (4); rebuilt and hooked. Slot overrides (hooked, the vtable slot in brackets): Worker CellFlagClear 0x524E80 [5] (calls the base's arg nibble getter 0x5239F0, rebuilt as `CWalking::ArgLowNibble`) and RecordValue 0x524EC0 [7] (high word of +4); Catapult CellFlagClear 0x524F80 [5], CellClosed 0x524FA0 [6] (a seven-cell neighbour test, the order does not change the result), RecordValue 0x525040 [7], RecordIndex 0x525070 [16] (both read the index table 0x9A4128 and clamp words of 0x8000 or more to 0); Ship CellFlagClear 0x525440 [5] and CellClosed 0x525470 [6]. Checked: 2073 hooks, checkrets 0 mismatches; romans1 seed trace identical with the 13 hooks left out (7 of 7 lines); the ship test (`viking-ship-move.ps1`) with the three ship hooks left out: 8 of 8 tick lines identical. Not verified: the hooks themselves were not counted, so the Worker and Catapult overrides, and the ship's cell overrides, may not run in these tests (the catapult has no test at all); the catapult's neighbour test is verified by reading only. Base slots 8 (`CWalking::PendingNextPos`, 0x524CC0: nextPos while the state is 6 or 9) and 13 (`CWalking::Priority`, 0x524BD0: the state-dependent value; its only caller is Walk's test at CWalking_Walk.cpp:307) are rebuilt and hooked; the seed trace is identical with both left out, and with Priority forced to 0 (a mutation, removed again) romans1 is identical too, so neither is shown to run there. Base slot 9 (`CWalking::NextStep`, 0x524D00: the record values of two cells, then FindPath when they differ) is rebuilt and hooked; romans1 and vikings1 are identical with it left out, but no test shows it runs (not counted). Still original: the scans (slot 4: 0x524700, Catapult 0x525170, Ship 0x5254D0) and the search wrappers and searches (slot 17: 0x524EE0, 0x525090, 0x525490; the Ship search calls 0x526D90).
 */

/* CWalkingNormal.cpp - CWalkingNormal (CWalking.hpp): 0x524D90 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/movement/CWalkingNormal.hpp"

namespace game {
namespace movement {

/* 0x524D90 (thiscall, one argument): the walker of the normal kind (RTTI CWalkingNormal, vtable 0x5F93C8); kind 0, the int at +0x34 is arg */
CWalkingNormal::CWalkingNormal(int arg) : CWalkingBase(0, arg)
{
}

/* 0x524DD0 (thiscall, one argument): the deleting destructor of CWalkingNormal (vtable 0x5F93C8). It runs the base
   destructor (DestroyBase, through the thunk 0x524DF0) and frees the object when bit 0 of flags is set */
void *CWalkingNormal::DeletingDestructor(int flags)
{
    this->CWalkingNormal::~CWalkingNormal();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x524DC0 (thiscall, no argument; slot 15 of the vtable 0x5F93C8): the kind of the normal walker, 0 */
int CWalkingNormal::Kind()
{
    return 0;
}

}
}

CC_THISCALL game::movement::CWalking *S4R_CWalkingNormal_Construct(game::movement::CWalking *self, int arg)
{
    return new (self) game::movement::CWalkingNormal(arg);
}

CC_THISCALL void *S4R_CWalkingNormal_DeletingDestructor(game::movement::CWalking *self, int flags)
{
    return static_cast<game::movement::CWalkingNormal *>(self)->CWalkingNormal::DeletingDestructor(flags);
}

CC_THISCALL int S4R_CWalkingNormal_Kind(game::movement::CWalking *self)
{
    return static_cast<game::movement::CWalkingNormal *>(self)->CWalkingNormal::Kind();
}

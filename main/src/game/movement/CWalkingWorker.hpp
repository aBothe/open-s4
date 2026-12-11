/* game/movement/CWalkingWorker.hpp - the walker of the worker kind (RTTI CWalkingWorker, vtable 0x5F9414), see CWalking.hpp */
#ifndef S4R_CWALKINGWORKER_HPP
#define S4R_CWALKINGWORKER_HPP

#include "msvc6.h"
#include "game/movement/CWalking.hpp"

/* CWalkingWorker.cpp */

namespace game {
namespace movement {

class CWalkingWorker {
public:
    /* 0x524E00 (thiscall, one argument): the walker of the worker kind (RTTI CWalkingWorker, vtable 0x5F9414); kind 0, the int at +0x34 is arg | 0x10 */
    static CWalking *Construct(CWalking *self, int arg);
    /* 0x524E50 (thiscall, one argument): the deleting destructor of CWalkingWorker (vtable 0x5F9414): the base
       destructor, then free when bit 0 of flags is set */
    static void *DeletingDestructor(CWalking *self, int flags);
    /* 0x524E40 (thiscall, no argument; slot 15): the kind of the worker, 1 */
    static int Kind();
    /* 0x524E80 (thiscall, one argument; slot 5): the worker's CellFlagClear. The cell's record index (from the table
       at 0x9A4124, indexed by the cell) must be 10 or more; then the low nibble of the record's dword at +0 must be
       the walker's arg nibble (the record of the index is the one the walker is in). Otherwise 0 */
    static int CellFlagClear(CWalking *self, int cell);
    /* 0x524EC0 (thiscall, one argument; slot 7): the worker's RecordValue. The high word at +4 of the record of the
       walker index (not the low word as in the base class) */
    static int RecordValue(CWalking *self, int index);
};

}
}

CC_THISCALL game::movement::CWalking *S4R_CWalkingWorker_Construct(game::movement::CWalking *self, int arg);
CC_THISCALL void *S4R_CWalkingWorker_DeletingDestructor(game::movement::CWalking *self, int flags);
CC_THISCALL int S4R_CWalkingWorker_Kind(game::movement::CWalking *self);
CC_THISCALL int S4R_CWalkingWorker_CellFlagClear(game::movement::CWalking *self, int cell);
CC_THISCALL int S4R_CWalkingWorker_RecordValue(game::movement::CWalking *self, int index);

#endif

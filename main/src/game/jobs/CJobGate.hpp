/* game/jobs/CJobGate.hpp - CJobGate (a guess, no RTTI: named after its job): the gate that hands an object of the
   object table to a job. It keeps a list of job records (CJobRecordList at +0xB0), two counters (+0xC0, +0xC4) that
   the records' weights are added to, and a limit (+0xC8). The rebuilt chain, the original's addresses:
     CJobGate::Assign       0x466350 (the dispatch)
     CJobGate::CanAdd       0x466C10 (the guard)
     CJobRecordList insert  0x467020 (CJobRecordList.cpp)
     CJobRecord copy        0x4672F0 (CJobRecord.cpp)
     ObjectBase::UnregisterUnlessHeld 0x4729F0 (ObjectBase.cpp)
     ObjectBase::UnregisterFromLogicUpdate   0x470CA0 (ObjectBase.cpp, hooked earlier)
     GoalTable::SendOwnGoal           0x454010 (hooked earlier) */
#ifndef S4R_JOBGATE_HPP
#define S4R_JOBGATE_HPP

#include "msvc6.h"
#include "game/jobs/CJobRecordList.hpp"

namespace game::jobs {

class CJobGate {
public:
    /* 0x466C10 (thiscall, the kind and the word as stack arguments; ret 8): may a job of this kind and word be added.
       Kind 1 (a settler) adds 1; kind 4 with word 4 or 5 adds 5; other kinds are refused. The counters at +0xC0 and +0xC4
       plus that step must not exceed the limit at +0xC8. */
    bool CanAdd(unsigned kind, unsigned word);

    /* 0x466350 (thiscall, the object table index as the stack argument; ret 4): gives the object of the index a job.
       It is refused when the guard refuses it, or when the object is neither a settler (kind 1) nor a vehicle (kind 2 or
       4). A settler gets its goal (GoalTable::SendOwnGoal), its slot 14 (UnregisterAndHold), and its task is cleared;
       a vehicle is released (UnregisterUnlessHeld, then its task cleared). Both then clear the flags at +0x14 with the
       mask 0xFFFFDEFF. Returns true when a record was added. */
    bool Assign(unsigned index);

    /* +0x00 .. +0xAF: not known yet (the gate's first fields) */
    uint8_t unknown00[0xB0];

    CJobRecordList list;   /* +0xB0: the job records (first at +0xB4, last at +0xB8, end at +0xBC) */

    int32_t counterA;      /* +0xC0: the sum of the weights times the step, for the guard */
    int32_t counterB;      /* +0xC4: the same, the second counter */
    int32_t limit;         /* +0xC8: the limit the guard checks the counters against */
};

static_assert(offsetof(CJobGate, list) == 0xB0, "the list is at +0xB0");
static_assert(offsetof(CJobGate, counterA) == 0xC0, "counterA");
static_assert(offsetof(CJobGate, counterB) == 0xC4, "counterB");
static_assert(offsetof(CJobGate, limit) == 0xC8, "limit");

}

/* the hook entries (thiscall) */
bool CC_THISCALL S4R_CJobGate_Assign(game::jobs::CJobGate *self, unsigned index);
bool CC_THISCALL S4R_CJobGate_CanAdd(game::jobs::CJobGate *self, unsigned kind, unsigned word);

#endif

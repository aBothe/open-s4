/* game/ai/CAITaskForceGroup.hpp - CAITaskForceGroup (RTTI, vtable 0x5F762C): the owner of the task forces. It keeps the
   task forces in nine per-type lists (the list index is CAITaskForce::listIndex, the lists are linked by listPrev and
   listNext), and counts them: the total, per type and per subtype (CAITaskForce::subtype).
   Verified here (disassembly): the constructor (0x514C90, stores the vtable, zeroes the body and keeps its argument at
   +0x04), the destructor body (0x514CC0, which stores the vtable and clears the lists), the clearing of the lists
   (0x514D00: each task force is deleted through its slot 2), AddTaskForce (0x514D30) and RemoveTaskForce (0x514D80).
   Rebuilt: slot 1, the save (0x514ED0; it walks eight lists from +0x6C, so the list at +0x68 is not saved; see the .cpp). Rebuilt: slot 0, the load (0x514DE0, which takes its members from the bucket 0x514CD0). Not rebuilt: CreateTaskForce (0x514CD0 is the bucket getter, see AIConstants.hpp); the factory 0x515060 is not analysed yet, which
   factory 0x515060, not analysed yet). The binary's size of the object is 0x8C (the constructor zeroes up to there).
   Namespace game::ai. */
#ifndef S4R_CAITASKFORCEGROUP_HPP
#define S4R_CAITASKFORCEGROUP_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai::taskforce {

class CAITaskForce;

#define VTBL_CAITaskForceGroup  ((const void *)EXE_ADDRESS(0x005F762C))

/* number of per-type lists and of per-type counts (the lists start at +0x68, the counts at +0x0C) */
constexpr int kTaskForceTypeCount = 9;
/* number of subtype counters (+0x30..+0x64, up to the lists; the highest subtype the binary uses is not checked) */
constexpr int kTaskForceSubtypeCount = 14;

class CAITaskForceGroup {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x514DE0 (slot 0, ret 8) */
    void Save(io::stream::CMemStream &stream);                                             /* 0x514ED0 (slot 1, ret 8) */

    const void *vtable;                                  /* +0x00: VTBL_CAITaskForceGroup */
    uint32_t arg;                                        /* +0x04: the constructor's argument (passed to the factory 0x515060) */
    int32_t count;                                       /* +0x08: all task forces in the lists */
    int32_t typeCounts[kTaskForceTypeCount];             /* +0x0C: task forces per list (type) */
    int32_t subtypeCounts[kTaskForceSubtypeCount];       /* +0x30: task forces per subtype */
    CAITaskForce *lists[kTaskForceTypeCount];            /* +0x68: first task force of each list */

    /* 0x514C90 (thiscall, one argument, ret 4): stores the vtable, zeroes the body and keeps the argument; returns this */
    CAITaskForceGroup *Construct(uint32_t argument);
    /* 0x514CC0 (thiscall, ret 0): the destructor body: stores the vtable, then clears the lists */
    void DtorBody();
    /* 0x514D00 (thiscall, ret 0): deletes every task force of every list (through its slot 2, with flag 1) */
    void ClearAll();
    /* 0x514D30 (thiscall, one argument, ret 4): adds a task force at the head of its list and counts it */
    void AddTaskForce(CAITaskForce *tf);
    /* 0x514CD0 (thiscall, one argument, ret 4; eax result; the name is a guess, the callers use it as the bucket of a type):
       the factory 0x515060 (cdecl; called with the group's arg and the type) makes a task force; a non-null one is added to
       the group. Returns the task force, or null. */
    CAITaskForce *CreateTaskForce(uint32_t type);
    /* 0x514D80 (thiscall, one argument, ret 4): unlinks a task force from its list and counts it out */
    void RemoveTaskForce(CAITaskForce *tf);
};

static_assert(sizeof(CAITaskForceGroup) == 0x8C, "CAITaskForceGroup: the constructor zeroes up to +0x8C");
static_assert(offsetof(CAITaskForceGroup, vtable) == 0x00, "CAITaskForceGroup::vtable");
static_assert(offsetof(CAITaskForceGroup, arg) == 0x04, "CAITaskForceGroup::arg");
static_assert(offsetof(CAITaskForceGroup, count) == 0x08, "CAITaskForceGroup::count");
static_assert(offsetof(CAITaskForceGroup, typeCounts) == 0x0C, "CAITaskForceGroup::typeCounts");
static_assert(offsetof(CAITaskForceGroup, subtypeCounts) == 0x30, "CAITaskForceGroup::subtypeCounts");
static_assert(offsetof(CAITaskForceGroup, lists) == 0x68, "CAITaskForceGroup::lists");

} /* namespace game::ai::taskforce */

/* hook entry points (CAITaskForceGroup.cpp) */
game::ai::taskforce::CAITaskForceGroup *CC_THISCALL S4R_CAITaskForceGroup_Construct(game::ai::taskforce::CAITaskForceGroup *self, uint32_t argument); /* 0x514C90 (ret 4) */
void CC_THISCALL S4R_CAITaskForceGroup_DtorBody(game::ai::taskforce::CAITaskForceGroup *self);                                           /* 0x514CC0 (ret 0) */
void CC_THISCALL S4R_CAITaskForceGroup_ClearAll(game::ai::taskforce::CAITaskForceGroup *self);                                           /* 0x514D00 (ret 0) */
void CC_THISCALL S4R_CAITaskForceGroup_AddTaskForce(game::ai::taskforce::CAITaskForceGroup *self, game::ai::taskforce::CAITaskForce *tf);          /* 0x514D30 (ret 4) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceGroup_CreateTaskForce(game::ai::taskforce::CAITaskForceGroup *self, uint32_t type); /* 0x514CD0 (ret 4) */
void CC_THISCALL S4R_CAITaskForceGroup_RemoveTaskForce(game::ai::taskforce::CAITaskForceGroup *self, game::ai::taskforce::CAITaskForce *tf);       /* 0x514D80 (ret 4) */
void CC_STDCALL S4R_CAITaskForceGroup_Save(game::ai::taskforce::CAITaskForceGroup *self, io::stream::CMemStream *stream);                             /* 0x514ED0 (slot 1, ret 8) */
void CC_STDCALL S4R_CAITaskForceGroup_Load(game::ai::taskforce::CAITaskForceGroup *self, io::stream::CMemStream *stream);                             /* 0x514DE0 (slot 0, ret 8) */

#endif

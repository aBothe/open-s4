/* game/ai/taskforce/CAITaskForceReservoir.hpp - CAITaskForceReservoir (vtable 0x5F6958), a task force of the reservoir kind,
   namespace game::ai::taskforce.
   Rebuilt here (disassembly): slot 4 (0x50CAF0, Unused: returns -1, stdcall with one argument, ret 4) and slot 3 (0x514750,
   ReleaseObject: when the object in the argument is not null, its virtual slot 2 is called with 1, thiscall, ret 0).
   Neither uses the task force's own fields, so both are static members.
   Not rebuilt: slot 0 (0x514A90), slot 1 (0x514B70), slot 2 (the deleting destructor 0x50CB30, which calls the base
   destructor 0x514720), and slot 5 (0x5147B0, the list add that CAITaskForceSquad's AddMember also calls). */
#ifndef S4R_CAITASKFORCERESERVOIR_HPP
#define S4R_CAITASKFORCERESERVOIR_HPP

#include "msvc6.h"

namespace game::ai::taskforce {

#define VTBL_CAITaskForceReservoir ((const void *)0x005F6958)

struct CAITaskForceReservoir {
    /* 0x50CAF0 (slot 4, stdcall, one argument; ret 4): always -1 */
    static int32_t Unused(void *arg);

    /* 0x514750 (slot 3, thiscall on the object given: no task force fields; ret 0). A null object does nothing. Otherwise the
       object's virtual slot 2 is called with 1. */
    static void ReleaseObject(void *obj);
};

}

/* hook entry points (CAITaskForceReservoir.cpp): the calling conventions of the originals */
int32_t CC_STDCALL S4R_CAITaskForceReservoir_Slot4_50CAF0(void *arg);
void CC_THISCALL S4R_CAITaskForceReservoir_Slot3_514750(void *obj);

#endif

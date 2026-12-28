/* game/ai/taskforce/CAITaskForceReservoir.hpp - CAITaskForceReservoir (vtable 0x5F6958), a task force of the reservoir kind,
   namespace game::ai::taskforce, derived from CAITaskForce.
   Rebuilt here (disassembly): slot 4 (0x50CAF0, Unused: returns -1, stdcall with one argument, ret 4). It uses no fields, so
   it is a static member.
   The other slots are rebuilt in the base and derived task-force code (CAITaskForce.cpp): slot 0 (0x514A90) and slot 1
   (0x514B70) are the base load and save, slot 2 (0x50CB30) the derived scalar destructor, slot 3 (0x514750) the base
   Delete, slot 5 (0x5147B0) the base AddChild, and slot 10 (0x50CB20) an empty function. */
#ifndef S4R_CAITASKFORCERESERVOIR_HPP
#define S4R_CAITASKFORCERESERVOIR_HPP

#include "msvc6.h"

namespace game::ai::taskforce {

#define VTBL_CAITaskForceReservoir ((const void *)EXE_ADDRESS(0x005F6958))

struct CAITaskForceReservoir {
    /* 0x50CAF0 (slot 4, stdcall, one argument; ret 4): always -1 */
    static int32_t Unused(void *arg);
};

}

/* hook entry point (CAITaskForceReservoir.cpp): the calling convention of the original */
int32_t CC_STDCALL S4R_CAITaskForceReservoir_Slot4_50CAF0(void *arg);

#endif

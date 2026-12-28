/* game/ai/taskforce/CAITaskForcePriests.hpp - CAITaskForcePriests (vtable 0x5F7844): the priest task force, derived from
   CAITaskForceDerived. Its vtable slot 9 (0x516DA0, IsAddEntityOk) is its own; slot 10
   (0x516DD0, TimedRetarget) and the rest come from the base. IsAddEntityOk takes no object (no this): it is a static member. Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCEPRIESTS_HPP
#define S4R_CAITASKFORCEPRIESTS_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceDerived.hpp"

namespace game::ai::taskforce {

#define VTBL_CAITaskForcePriests ((const void *)EXE_ADDRESS(0x005F7844))

/* the object kind (the nibble from AIObjectTable) that a priest task force takes */
#define AI_TF_PRIEST_KIND        6

class CAITaskForcePriests : public CAITaskForceDerived {
public:
    /* 0x516DA0 (vtable slot 9, stdcall, one argument (the entity id), ret 4): true when the entity's kind is a priest (6);
       otherwise it logs "CAITaskForcePriests::IsAddEntityOk(): Entity %i is not a priest!" (0x508FA0) and returns false. */
    static bool IsAddEntityOk(uint32_t entity);

    /* 0x516A80 (thiscall, three stack arguments, ret 0xC; returns this): the priest constructor. The base constructor (0x514690)
       with the list index 3, then the vtable 0x5F7844 and nextTime60 cleared. */
    CAITaskForcePriests *Construct(uint32_t flagsA, int32_t subtypeIn, uint32_t flagsB);

    /* 0x516AB0 (vtable slot 2, thiscall, one stack argument (the flags), ret 4): the scalar deleting destructor. */
    CAITaskForcePriests *ScalarDtor(uint32_t flags);

    /* 0x516AE0 (cdecl, four stack arguments: race, player, kind, flags; ret 0; returns eax: the new priest or 0): the race
       (0..4) picks the variant's vtable (0: 0x5F7934, 1: 0x5F78F8, 2: 0x5F78BC, 4: 0x5F7880; 3 and above 4 give 0). The block
       of 0x64 bytes comes from operator new (0x5B0242); the constructor runs with (player, kind, flags) and the vtable is stored
       after it. The original's EH frame (handler 0x5BACEC) only unwinds a failed constructor; it is not reproduced. */
    static uint32_t CreateByRace(uint32_t race, uint32_t player, uint32_t kind, uint32_t flags);
};

} /* namespace game::ai::taskforce */

/* hook entry point (CAITaskForcePriests.cpp) */
bool CC_STDCALL S4R_CAITaskForcePriests_IsAddEntityOk_516DA0(uint32_t entity); /* 0x516DA0 (stdcall, ret 4) */
game::ai::taskforce::CAITaskForcePriests *CC_THISCALL S4R_CAITaskForcePriests_Construct(game::ai::taskforce::CAITaskForcePriests *self, uint32_t flagsA, int32_t subtypeIn, uint32_t flagsB); /* 0x516A80 (ret 0xC) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriests_ScalarDtor_516AB0(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516AB0 (slot 2, ret 4) */
uint32_t CC_CDECL S4R_CAITaskForcePriests_CreateByRace_516AE0(uint32_t race, uint32_t player, uint32_t kind, uint32_t flags); /* 0x516AE0 (cdecl, four arguments, ret 0) */

#endif

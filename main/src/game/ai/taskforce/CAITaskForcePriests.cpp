/**
 * @file CAITaskForcePriests.cpp
 * @brief CAITaskForcePriests (namespace game::ai::taskforce): the priest task force base
 * @details
 *   IsAddEntityOk (0x516DA0, vtable 0x5F7844 slot 9, static, stdcall, ret 4): true when the entity's kind nibble
 *   (AIObjectTable::ObjectKindNibble) is 6; else it logs the game's string at 0x660330 through 0x508FA0 and returns false.
 *   ScalarDtor (0x516AB0, vtable 0x5F7844 slot 2) runs the shared body (CAITaskForceEx::ScalarDtor, 0x50CB70).
 *   The class derives from CAITaskForceDerived. The Roman, Viking, Maya and Trojan variants are in their own files.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/AILog.hpp"

namespace game::ai::taskforce {

/* the game's printf-style log (0x508FA0, cdecl, format and arguments) */

/* 0x516DA0 (stdcall, one argument, ret 4; no this): the kind of the entity must be AI_TF_PRIEST_KIND. The log text is the
   game's own string at 0x660330. */
bool CAITaskForcePriests::IsAddEntityOk(uint32_t entity) {
    if (S4R_AIObjectTable_KindNibble(entity) == AI_TF_PRIEST_KIND) {
        return true;
    }
    S4R_AILog("CAITaskForcePriests::IsAddEntityOk(): Entity %i is not a priest!", entity);
    return false;
}

/* 0x516AB0 (thiscall, ret 4), vtable slot 2: the shared task-force destructor body (CAITaskForceEx). */
CAITaskForcePriests *CAITaskForcePriests::ScalarDtor(uint32_t flags) {
    return static_cast<CAITaskForcePriests *>(S4R_CAITaskForceEx_ScalarDtor(this, flags));
}

/* 0x516A80 (thiscall, three stack arguments, ret 0xC; returns this): the priest constructor. The base constructor (0x514690)
   gets flagsA, the list index 3, the subtype and flagsB; then the vtable 0x5F7844 is stored and nextTime60 is cleared. */
CAITaskForcePriests *CAITaskForcePriests::Construct(uint32_t flagsA, int32_t subtypeIn, uint32_t flagsB)
{
    CAITaskForce::Construct(flagsA, 3, subtypeIn, flagsB);
    vtable = VTBL_CAITaskForcePriests;
    nextTime60 = 0;
    return this;
}

/* 0x516AE0 (cdecl, four stack arguments: race, player, kind, flags; ret 0; returns eax). The race selects the vtable through a
   switch: 0 Roman (0x5F7934), 1 Viking (0x5F78F8), 2 Maya (0x5F78BC), 4 Trojan (0x5F7880); 3 and the values above 4 return 0
   without an allocation. Then operator new (0x5B0242) gives 0x64 bytes (0 gives 0), the constructor 0x516A80 runs with
   (player, kind, flags) and the vtable is stored after it. The original's EH frame is not reproduced: it only unwinds a failed
   constructor (no catch block). */
uint32_t CAITaskForcePriests::CreateByRace(uint32_t race, uint32_t player, uint32_t kind, uint32_t flags)
{
    uint32_t vtable = 0;
    switch (race) {
    case 0:
        vtable = EXE_ADDRESS(0x005F7934u);
        break;
    case 1:
        vtable = EXE_ADDRESS(0x005F78F8u);
        break;
    case 2:
        vtable = EXE_ADDRESS(0x005F78BCu);
        break;
    case 4:
        vtable = EXE_ADDRESS(0x005F7880u);
        break;
    default:
        return 0;
    }
    void *block = msvc6::OperatorNew(0x64u);
    if (block == nullptr) {
        return 0;
    }
    CAITaskForcePriests *priest = static_cast<CAITaskForcePriests *>(block);
    priest->Construct(player, static_cast<int32_t>(kind), flags);
    *reinterpret_cast<uint32_t *>(block) = vtable;
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(block));
}

} /* namespace game::ai::taskforce */

/* 0x516A80 */
game::ai::taskforce::CAITaskForcePriests *CC_THISCALL S4R_CAITaskForcePriests_Construct(game::ai::taskforce::CAITaskForcePriests *self, uint32_t flagsA, int32_t subtypeIn, uint32_t flagsB) {
    game::ai::taskforce::CAITaskForcePriests *r = self->Construct(flagsA, subtypeIn, flagsB);
    /* not a tail call: a jump at the end would hide this function's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_CDECL S4R_CAITaskForcePriests_CreateByRace_516AE0(uint32_t race, uint32_t player, uint32_t kind, uint32_t flags) {
    const uint32_t r = game::ai::taskforce::CAITaskForcePriests::CreateByRace(race, player, kind, flags);
    /* not a tail call: keeps the ret of this function visible to tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriests_ScalarDtor_516AB0(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForcePriests *r = reinterpret_cast<game::ai::taskforce::CAITaskForcePriests *>(self)->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

bool CC_STDCALL S4R_CAITaskForcePriests_IsAddEntityOk_516DA0(uint32_t entity) {
    bool r = game::ai::taskforce::CAITaskForcePriests::IsAddEntityOk(entity);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/**
 * @file CAITaskForcePriests.cpp
 * @brief CAITaskForcePriests (namespace game::ai::taskforce): the priest task force base
 * @details
 *   IsAddEntityOk (0x516DA0, stdcall in the original, ret 4): true when the entity's kind nibble (AIObjectTable::ObjectKindNibble)
 *   is 6; else it logs the game's string through 0x508FA0 and returns false.
 *   CreateByRace (0x516AE0) places the variant (Roman, Viking, Maya or Trojan) in an operator new block of 0x64 bytes.
 *   The class derives from CAITaskForceDerived; the four variants are in their own files.
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"
#include "game/ai/taskforce/CAITaskForcePriestsRoman.hpp"
#include "game/ai/taskforce/CAITaskForcePriestsViking.hpp"
#include "game/ai/taskforce/CAITaskForcePriestsMaya.hpp"
#include "game/ai/taskforce/CAITaskForcePriestsTrojan.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/AILog.hpp"

namespace game::ai::taskforce {

/* 0x516DA0 (slot 9, one argument, ret 4): see the header; the entity's kind must be AI_TF_PRIEST_KIND */
bool CAITaskForcePriests::IsAddEntityOk(uint32_t entity)
{
    return EntityIsPriest(entity);
}

/* the test of 0x516DA0 without the object: the kind of the entity must be AI_TF_PRIEST_KIND (6). The log text is the game's
   own string at 0x660330. */
bool CAITaskForcePriests::EntityIsPriest(uint32_t entity)
{
    if (S4R_AIObjectTable_KindNibble(entity) == AI_TF_PRIEST_KIND) {
        return true;
    }
    S4R_AILog("CAITaskForcePriests::IsAddEntityOk(): Entity %i is not a priest!", entity);
    return false;
}

/* 0x516A80 (thiscall, three stack arguments, ret 0xC; returns this): the base constructor with the list index 3; nextTime60 is cleared */
CAITaskForcePriests *CAITaskForcePriests::Construct(uint32_t flagsA, int32_t subtypeIn, uint32_t flagsB)
{
    CAITaskForce::Construct(flagsA, 3, subtypeIn, flagsB);
    nextTime60 = 0;
    return this;
}

/* 0x516AE0 (cdecl, four stack arguments: race, player, kind, flags; ret 0; returns eax): see the header. The races 0, 1, 2 and 4
   are the Roman, Viking, Maya and Trojan priests; 3 and above 4 return 0 without an allocation; a failed allocation returns 0. */
uint32_t CAITaskForcePriests::CreateByRace(uint32_t race, uint32_t player, uint32_t kind, uint32_t flags)
{
    if (race == 3 || race > 4)
        return 0;
    void *const block = msvc6::OperatorNew(0x64u);
    if (block == nullptr)
        return 0;
    CAITaskForcePriests *priest = nullptr;
    switch (race) {
    case 0:
        priest = ::new (block) CAITaskForcePriestsRoman();
        break;
    case 1:
        priest = ::new (block) CAITaskForcePriestsViking();
        break;
    case 2:
        priest = ::new (block) CAITaskForcePriestsMaya();
        break;
    default:
        priest = ::new (block) CAITaskForcePriestsTrojan();
        break;
    }
    priest->Construct(player, static_cast<int32_t>(kind), flags);
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(priest));
}

} /* namespace game::ai::taskforce */

/* 0x516A80 (thiscall, ret 0xC) */
game::ai::taskforce::CAITaskForcePriests *CC_THISCALL S4R_CAITaskForcePriests_Construct(game::ai::taskforce::CAITaskForcePriests *self, uint32_t flagsA, int32_t subtypeIn, uint32_t flagsB) {
    game::ai::taskforce::CAITaskForcePriests *r = self->Construct(flagsA, subtypeIn, flagsB);
    /* not a tail call: a jump at the end would hide this function's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x516AE0 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CAITaskForcePriests_CreateByRace_516AE0(uint32_t race, uint32_t player, uint32_t kind, uint32_t flags) {
    const uint32_t r = game::ai::taskforce::CAITaskForcePriests::CreateByRace(race, player, kind, flags);
    /* not a tail call: keeps the ret of this function visible to tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x516DA0 (stdcall, one argument, ret 4; no this) */
bool CC_STDCALL S4R_CAITaskForcePriests_IsAddEntityOk_516DA0(uint32_t entity) {
    bool r = game::ai::taskforce::CAITaskForcePriests::EntityIsPriest(entity);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/* 0x516AB0 (slot 2, thiscall, one argument, ret 4): the scalar destructor of the Priests class (the base's ScalarDtor) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriests_ScalarDtor_516AB0(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForce *r = self->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/*
 * EcoGoalPlan_Destructor.cpp - the destructor body of EcoGoalPlan (0x19804A10, thiscall, no arguments; ret 0), with its thunk.
 * The SEH frame of the listing is not reproduced: it only restores the frame on the normal path.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/planning/EcoGoalPlan.hpp"

namespace engine::economyai {

namespace {

/* The vtable of EcoGoalPlan (0x19816170) and the base table it is reset to (0x198160D0). */
constexpr uintptr_t kGoalPlanVtableAddress = 0x19816170u;
constexpr uintptr_t kBaseVtableAddress = 0x198160D0u;

/* A word of the object that holds an address. */
void *WordAsPointer(int32_t word)
{
    return reinterpret_cast<void *>(static_cast<uintptr_t>(static_cast<uint32_t>(word)));
}

} /* namespace */

/* 0x19804A10 (thiscall, no arguments; ret 0): see EcoGoalPlan.hpp. The original's frees are in this order: the object at +0x2C
 * (its deleting destructor, flag 1), the block at +0x44, then the block at +0x34. The two stores to +0x38 and +0x48 made
 * before the frees are overwritten by the clears after them, so they are not kept. */
void EcoGoalPlan::DestructorBody()
{
    vtable = reinterpret_cast<void *>(kGoalPlanVtableAddress);

    if (unmappedWordAt2C != 0) {
        void *object = WordAsPointer(unmappedWordAt2C);
        /* slot 0 of the object's table: the deleting destructor, thiscall with the flag 1 as its one argument */
        reinterpret_cast<void *(CC_THISCALL *)(void *, uint8_t)>(
            reinterpret_cast<uintptr_t>(VFUNC(object, 0)))(object, 1);
    }

    EconomyDelete(WordAsPointer(unmappedWordAt44));
    unmappedWordAt44 = 0;
    unmappedWordAt48 = 0;
    unmappedWordAt4C = 0;

    EconomyDelete(WordAsPointer(unmappedWordAt34));
    unmappedWordAt34 = 0;
    unmappedWordAt38 = 0;
    unmappedWordAt3C = 0;

    vtable = reinterpret_cast<void *>(kBaseVtableAddress);
}

/* ---- thunk: original calling convention and ret N ---- */

void CC_THISCALL S4R_EcoGoalPlan_DestructorBody(EcoGoalPlan *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */

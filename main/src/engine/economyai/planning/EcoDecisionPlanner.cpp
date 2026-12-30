/*
 * EcoDecisionPlanner.cpp - the functions of EcoDecisionPlanner that this port covers. The thunks at the bottom keep the
 * calling convention and the ret N of each original entry. Every function is checked against its listing (see the comment
 * above it).
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoDecisionPlanner.hpp"

namespace engine {
namespace economyai {

/* 0x19813A80 (slot 9; thiscall, ret 8):
 *   eax = 0; if kind < 4 (signed) return 0; if kind <= 5 return 2; if kind == 8 return 2; return 0. */
int32_t EcoDecisionPlanner::ClassifyKindFourFiveEight(int32_t kind, int32_t unused) const
{
    (void)unused;
    if (kind < 4)
        return 0;
    if (kind <= 5)
        return 2;
    if (kind == 8)
        return 2;
    return 0;
}

/* 0x19813C90 (slot 2; thiscall, ret 8): mov eax, 1; ecx = kind - 2; if ecx == 0 then eax = 2; ret 8 */
int32_t EcoDecisionPlanner::ClassifyKindTwoOrOne(int32_t kind, int32_t unused) const
{
    (void)unused;
    return kind == 2 ? 2 : 1;
}

/* 0x198130B0 (thiscall, ret 0):
 *   push ecx (this); mov eax, ecx; mov cl, [esp+3]  (the high byte of the pushed this); mov [eax+0x3C], cl;
 *   zero the dwords at +0x40, +0x44, +0x48; pop ecx; ret.
 * bug of the original kept: the stored byte is the high byte of this, read back from the pushed ecx. */
void EcoDecisionPlanner::ResetState()
{
    stateByte = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
    counterA = 0;
    counterB = 0;
    counterC = 0;
}

/* 0x19813A80 thunk: ClassifyKindFourFiveEight (thiscall, two stack arguments; ret 8; eax = the class) */
int32_t CC_THISCALL S4R_EcoDecisionPlanner_ClassifyKindFourFiveEight(EcoDecisionPlanner *self, int32_t kind, int32_t unused)
{
    const int32_t result = self->ClassifyKindFourFiveEight(kind, unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19813C90 thunk: ClassifyKindTwoOrOne (thiscall, two stack arguments; ret 8; eax = the class) */
int32_t CC_THISCALL S4R_EcoDecisionPlanner_ClassifyKindTwoOrOne(EcoDecisionPlanner *self, int32_t kind, int32_t unused)
{
    const int32_t result = self->ClassifyKindTwoOrOne(kind, unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x198130B0 thunk: ResetState (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_EcoDecisionPlanner_ResetState(EcoDecisionPlanner *self)
{
    self->ResetState();
    S4R_NO_TAIL_JUMP();
}

} /* namespace economyai */
} /* namespace engine */

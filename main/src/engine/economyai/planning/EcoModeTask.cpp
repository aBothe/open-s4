/*
 * EcoModeTask.cpp - EcoModeTask (vtable 0x198161C4) of EconomyAI.dll. Names are guesses (see the header). The thunks at the
 * bottom keep the calling convention and the ret N of each original entry.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/planning/EcoModeTask.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"

namespace engine::economyai {

namespace {

/* 0x19802C90 (thiscall, ret 0): the base constructor, sets the base vtable 0x198160D0 (called by address) */
using EcoModeTaskBaseConstructFn = void(CC_THISCALL *)(void *self);

/* 0x19806050 (thiscall, ret 0): the body of the destructor (not rebuilt yet) */
using EcoModeTaskBodyFn = void(CC_THISCALL *)(void *self);

/* 0x1980EAC0 (thiscall, four arguments; ret 0x10; returns a count): called on the owner (not rebuilt yet) */
using EcoModeTaskCountFn = int32_t(CC_THISCALL *)(void *self, int32_t mode, int32_t fourthArgument, int32_t zero,
                                                  int32_t one);

/* the slot 26 (0x68) of the evaluator object: stdcall, the object as the first stack argument */
using EcoModeTaskEvaluatorSlotFn = void(CC_STDCALL *)(void *evaluator, int32_t firstArgument);

/* 0x198161C4: the vtable of this class */
constexpr uint32_t kEcoModeTaskVtable = 0x198161C4u;

} /* namespace */

/* 0x19805F90 (thiscall, five arguments; ret 0x14; returns this):
 *   call 0x19802C90; +0x3C = fifth; +0x44 = +0x48 = fourth; +0x30 = second; +0x54 = mode; +0x10 = +0x14 = 2; +0x34 = 0;
 *   +0x38 = 1; +0x2C = first; +0x59, +0x40, +0x64, +0x65 = 0; vptr 0x198161C4; then the mode minus 0xE (unsigned) picks the
 *   limits: 0 and 1 -> 0x18; 2 and 4 -> 0xB; 3 -> 9; other -> 0; +0x50 = 0 in every case. */
EcoModeTask *EcoModeTask::Construct(int32_t firstArgument, int32_t secondArgument, int32_t mode, int32_t fourthArgument,
                                    int32_t fifthArgument)
{
    reinterpret_cast<EcoModeTaskBaseConstructFn>(static_cast<uintptr_t>(0x19802C90u))(this);
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(kEcoModeTaskVtable));
    this->fifthArgument = fifthArgument;
    this->fourthArgument = fourthArgument;
    fourthArgumentCopy = fourthArgument;
    this->secondArgument = secondArgument;
    this->mode = mode;
    initialCode10 = 2;
    stateCode14 = 2;
    unmappedWordAt34 = 0;
    unmappedWordAt38 = 1;
    this->firstArgument = firstArgument;
    unmappedByteAt59 = 0;
    unmappedWordAt40 = 0;
    unmappedByteAt64 = 0;
    unmappedByteAt65 = 0;

    const uint32_t modeIndex = static_cast<uint32_t>(mode) - 0xEu;
    int32_t limit = 0;
    if (modeIndex <= 4u) {
        switch (modeIndex) {
        case 0u:
        case 1u:
            limit = 0x18;
            break;
        case 2u:
        case 4u:
            limit = 0xB;
            break;
        case 3u:
            limit = 9;
            break;
        }
    }
    limitAt50 = 0;
    limitAt4C = limit;
    return this;
}

/* 0x19805F50 (thiscall, one argument: flags; ret 4; returns this):
 *   push esi; mov esi,ecx; call 0x19806050; test byte [esp+8],1; je; push esi; call 0x19814822 (delete); mov eax,esi; ret 4 */
void *EcoModeTask::DeletingDestructor(uint32_t flags)
{
    reinterpret_cast<EcoModeTaskBodyFn>(static_cast<uintptr_t>(0x19806050u))(this);
    if ((flags & 1u) != 0)
        EconomyDelete(this);
    return this;
}

/* 0x198068D0 (thiscall, no arguments; ret 0; returns al):
 *   if +0x30 == 1 return 1; else al = evaluator slot 76 (0x130) (firstArgument); if al is 0, +0x14 = 3; return al.
 *   The evaluator is owner->parent->evaluatorObject (+0x28, +0x24, +0x18). */
bool EcoModeTask::CheckEvaluator()
{
    if (secondArgument == 1)
        return true;
    void *evaluator = owner->parent->evaluatorObject;
    const uint8_t accepted =
        reinterpret_cast<uint8_t(CC_THISCALL *)(void *, int32_t)>(VFUNC(evaluator, 76))(evaluator, firstArgument);
    if (accepted == 0)
        stateCode14 = 3;
    return accepted != 0;
}

/* 0x19806900 (thiscall, no arguments; ret 0; returns al):
 *   if +0x5C is 1 or 2: +0x20 = 0; +0x59 = 0; +0x68 -= 1; return (+0x68 < 1). Otherwise +0x68 = 5; return 0. */
bool EcoModeTask::CountDown()
{
    if (stateAt5C == 1 || stateAt5C == 2) {
        recordIdAt20 = 0;
        unmappedByteAt59 = 0;
        counterAt68 = counterAt68 - 1;
        return counterAt68 < 1;
    }
    counterAt68 = 5;
    return false;
}

/* 0x19806BC0 (thiscall, no arguments; ret 0; returns al):
 *   count = owner 0x1980EAC0 (mode, fourthArgument, 0, 1); if count >= 3 return 1. Otherwise the evaluator's slot 26 (0x68,
 *   stdcall) is called with firstArgument, +0x14 = 3 and return 0. The caller of this handler is not known. */
bool EcoModeTask::CheckModeThreshold()
{
    const int32_t count = reinterpret_cast<EcoModeTaskCountFn>(static_cast<uintptr_t>(0x1980EAC0u))(owner, mode,
                                                                                                     fourthArgument, 0, 1);
    if (count >= 3)
        return true;
    void *evaluator = owner->parent->evaluatorObject;
    reinterpret_cast<EcoModeTaskEvaluatorSlotFn>(VFUNC(evaluator, 26))(evaluator, firstArgument);
    stateCode14 = 3;
    return false;
}

/* ---- thunks: original calling convention and ret N ---- */

EcoModeTask *CC_THISCALL S4R_EcoModeTask_Construct(EcoModeTask *self, int32_t firstArgument, int32_t secondArgument,
                                                   int32_t mode, int32_t fourthArgument, int32_t fifthArgument)
{
    EcoModeTask *result = self->Construct(firstArgument, secondArgument, mode, fourthArgument, fifthArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_EcoModeTask_DeletingDestructor(EcoModeTask *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoModeTask_CheckEvaluator(EcoModeTask *self)
{
    const bool result = self->CheckEvaluator();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoModeTask_CountDown(EcoModeTask *self)
{
    const bool result = self->CountDown();
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_EcoModeTask_CheckModeThreshold(EcoModeTask *self)
{
    const bool result = self->CheckModeThreshold();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */

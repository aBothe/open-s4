/*
 * EcoModeTask_ConstructAndRunTemporary.cpp - EcoModeTask::ConstructAndRunTemporary (0x19805EC0), a name guess: the object gets
 * the base part and the vtable, a temporary EcoModeTask is built from the five arguments and its body runs. The exception frame
 * of the listing (state at [esp - 4], fs:[0]) is not reproduced; the stack temporary is the listing's 0x6C-byte object at
 * [esp + 0x1C] of the frame.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoModeTask.hpp"

namespace engine::economyai {

namespace {

/* 0x19806050 (thiscall, ret 0): the body of the EcoModeTask destructor (not rebuilt yet, called by address) */
using EcoModeTaskBodyFn = void(CC_THISCALL *)(void *self);

} /* namespace */

/* 0x19805EC0 (thiscall, five arguments; ret 0x14; returns this):
 *   call 0x19802C90 on this; vtable 0x198161C4; temporary.Construct(first, second, mode, fourth, fifth) (0x19805F90);
 *   0x19806050(temporary). Returns this in eax. */
EcoModeTask *EcoModeTask::ConstructAndRunTemporary(int32_t firstArgument, int32_t secondArgument, int32_t mode,
                                                   int32_t fourthArgument, int32_t fifthArgument)
{
    ConstructWithoutArguments();

    EcoModeTask temporary;
    temporary.Construct(firstArgument, secondArgument, mode, fourthArgument, fifthArgument);
    reinterpret_cast<EcoModeTaskBodyFn>(static_cast<uintptr_t>(0x19806050u))(&temporary);
    return this;
}

EcoModeTask *CC_THISCALL S4R_EcoModeTask_ConstructAndRunTemporary(EcoModeTask *self, int32_t firstArgument,
                                                                  int32_t secondArgument, int32_t mode,
                                                                  int32_t fourthArgument, int32_t fifthArgument)
{
    EcoModeTask *result = self->ConstructAndRunTemporary(firstArgument, secondArgument, mode, fourthArgument, fifthArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */

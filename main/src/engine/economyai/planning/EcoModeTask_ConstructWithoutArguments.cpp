/*
 * EcoModeTask_ConstructWithoutArguments.cpp - the constructor without arguments of EcoModeTask (0x19805F70, a name guess that
 * follows the class in EcoModeTask.hpp). The thunk keeps the calling convention and ret 0 of the original entry.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoModeTask.hpp"

namespace engine::economyai {

namespace {

/* 0x19802C90 (thiscall, ret 0): the base constructor, sets the base vtable 0x198160D0 (called by address) */
using EcoModeTaskBaseConstructFn = void(CC_THISCALL *)(void *self);

/* 0x198161C4: the vtable of EcoModeTask */
constexpr uint32_t kEcoModeTaskVtableAddress = 0x198161C4u;

} /* namespace */

/* 0x19805F70 (thiscall, no arguments; ret 0; returns this):
 *   push esi; mov esi,ecx; call 0x19802C90; mov [esi],0x198161C4; mov eax,esi; pop esi; ret */
EcoModeTask *EcoModeTask::ConstructWithoutArguments()
{
    reinterpret_cast<EcoModeTaskBaseConstructFn>(static_cast<uintptr_t>(0x19802C90u))(this);
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(kEcoModeTaskVtableAddress));
    return this;
}

EcoModeTask *CC_THISCALL S4R_EcoModeTask_ConstructWithoutArguments(EcoModeTask *self)
{
    EcoModeTask *result = self->ConstructWithoutArguments();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */

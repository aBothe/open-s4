/*
 * EcoCandidateEntry.cpp - constructor of EcoCandidateEntry (see EcoCandidateEntry.hpp) and its thunk.
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"

namespace engine {
namespace economyai {

/* 0x19802110 (thiscall, no arguments; ret 0; eax = this):
 *   mov eax,ecx; mov edx,1; xor ecx,ecx; mov [eax],0; mov [eax+0x14],0; mov [eax+4],1; mov [eax+8],0; mov [eax+0xC],0;
 *   mov [eax+0x10],1; ret */
EcoCandidateEntry *EcoCandidateEntry::Construct()
{
    nodes.head = nullptr;
    nodes.count = 1;
    nodes.cursor = nullptr;
    value0C = 0;
    value10 = 1;
    value14 = 0;
    return this;
}

/* 0x19802130 (thiscall, ret 0): a plain ret in the original */
void EcoCandidateEntry::OriginalDestructorBody(EcoCandidateEntry *entry)
{
    reinterpret_cast<void(CC_THISCALL *)(void *)>(static_cast<uintptr_t>(0x19802130u))(entry);
}

/* 0x19802110 thunk: Construct (thiscall, no arguments; ret 0; eax = this) */
EcoCandidateEntry *CC_THISCALL S4R_EcoCandidateEntry_Construct(EcoCandidateEntry *self)
{
    EcoCandidateEntry *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */

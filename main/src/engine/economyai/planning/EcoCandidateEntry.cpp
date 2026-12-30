/*
 * EcoCandidateEntry.cpp - constructor of EcoCandidateEntry (see EcoCandidateEntry.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoCandidateEntry.hpp"

namespace engine {
namespace economyai {

/* 0x19802110 (thiscall, no arguments; ret 0; eax = this):
 *   mov eax,ecx; mov edx,1; xor ecx,ecx; mov [eax],0; mov [eax+0x14],0; mov [eax+4],1; mov [eax+8],0; mov [eax+0xC],0;
 *   mov [eax+0x10],1; ret */
EcoCandidateEntry::EcoCandidateEntry()
{
    nodes.head = nullptr;
    nodes.count = 1;
    nodes.cursor = nullptr;
    value0C = 0;
    value10 = 1;
    value14 = 0;
}

} /* namespace economyai */
} /* namespace engine */

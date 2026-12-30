/*
 * EcoKindSlot.cpp - the constructor (0x198078D0) and the destructor (0x19807AA0) of EcoKindSlot (see EcoKindSlot.hpp).
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoKindSlot.hpp"

namespace engine::economyai {

/* 0x198078D0 (thiscall, no arguments; ret 0):
 *   push ecx; mov eax,ecx; mov cl,[esp+3]; mov [eax+0x1E0],cl; zero [eax+0x1E4], [eax+0x1E8], [eax+0x1EC]; pop ecx; ret
 * [esp+3] is byte 3 of the pushed ECX, so the stored byte is the high byte of this. */
EcoKindSlot::EcoKindSlot()
{
    entries.alloc = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
    entries.first = nullptr;
    entries.last = nullptr;
    entries.end = nullptr;
}

/* 0x19807AA0 (thiscall, no arguments; ret 0):
 *   push ecx; push esi; mov esi,ecx; push [esi+0x1E4]; call operator delete; add esp,4; zero the three words */
EcoKindSlot::~EcoKindSlot()
{
    operator delete(entries.first);
    entries.first = nullptr;
    entries.last = nullptr;
    entries.end = nullptr;
}

} /* namespace engine::economyai */

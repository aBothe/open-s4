/*
 * EcoKindSlotTable.cpp - the slot search of EconomyAI.dll (see EcoKindSlotTable.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoKindSlotTable.hpp"
#include "engine/economyai/sector/EcoKindSlot.hpp"

namespace engine::economyai {

namespace {

constexpr uint32_t kSlotCount = 7;

} /* namespace */

/* 0x1980D6D0 (stdcall, ret 8):
 *   mov ecx,[esp+4]; mov edx,[esp+8]; xor eax,eax; add ecx,0x1F4; loop: cmp [ecx],edx; je found; inc eax;
 *   add ecx,0x204; cmp eax,7; jl loop; mov eax,7; found: ret 8
 * The compare reads the dword at the slot start; the index is returned in eax, 7 when no slot matches. */
uint32_t EcoKindSlotTable::FindSlotIndex(const EcoKindSlot *slots, uint32_t value)
{
    for (uint32_t index = 0; index < kSlotCount; ++index) {
        if (slots[index].key == value)
            return index;
    }
    return kSlotCount;
}

} /* namespace engine::economyai */

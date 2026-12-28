/*
 * EcoKindSlotTable.cpp - the slot search of EconomyAI.dll (see EcoKindSlotTable.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoKindSlotTable.hpp"

namespace engine::economyai {

namespace {

/* byte offsets into the sector object (its type is not known): the first slot and the distance between slots */
constexpr uint32_t kFirstSlotOffset = 0x1F4;
constexpr uint32_t kSlotStride = 0x204;
constexpr uint32_t kSlotCount = 7;

} /* namespace */

/* 0x1980D6D0 (stdcall, ret 8):
 *   mov ecx,[esp+4]; mov edx,[esp+8]; xor eax,eax; add ecx,0x1F4; loop: cmp [ecx],edx; je found; inc eax;
 *   add ecx,0x204; cmp eax,7; jl loop; mov eax,7; found: ret 8
 * The compare reads the dword at the slot start; the index is returned in eax, 7 when no slot matches. */
uint32_t EcoKindSlotTable::FindSlotIndex(uint8_t *sector, uint32_t value)
{
    for (uint32_t index = 0; index < kSlotCount; ++index) {
        const uint32_t key = *reinterpret_cast<const uint32_t *>(sector + kFirstSlotOffset + index * kSlotStride);
        if (key == value)
            return index;
    }
    return kSlotCount;
}

/* hook thunk: 0x1980D6D0 (stdcall, ret 8) */
uint32_t CC_STDCALL S4R_EcoKindSlotTable_FindSlotIndex(uint8_t *sector, uint32_t value)
{
    uint32_t r = EcoKindSlotTable::FindSlotIndex(sector, value);
    /* not a tail call: a jump at the end would hide this slot's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

} /* namespace engine::economyai */

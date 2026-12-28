/* game/ai/FillStepSpanFromTables.cpp - 0x505590 (thiscall: out in ecx, four stack arguments; ret 0x10; returns out). The name is a
 * guess. The original, in order: out[0] = a0; out[1] = a1; out[2] = the word of the table 0x66E5BE at index a3, where a3 >= 0x4B
 * is read as 0x4A (an unsigned compare); out[3] = the word of the table 0x66E5BC at index a2 (no clamp). The table words are
 * loaded with the high half of the dword cleared. The table 0x66E5BE is CellOffsetTable::LastStepOfRing; 0x66E5BC is not named
 * there and is read by its address. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/ai/FillStepSpanFromTables.hpp"

namespace game::ai {

namespace {

const uintptr_t kLastStepTableAddress = EXE_ADDRESS(0x0066E5BEu);
const uintptr_t kSecondTableAddress = EXE_ADDRESS(0x0066E5BCu);
constexpr uint32_t kLastStepClampLimit = 0x4Bu;
constexpr uint32_t kLastStepClampValue = 0x4Au;

/* a table word at a dword stride, zero-extended to a dword */
uint32_t StrideWordAt(uintptr_t tableAddress, uint32_t index)
{
    return *reinterpret_cast<const uint16_t *>(tableAddress + 4u * index);
}

} // namespace

/* 0x505590 (thiscall: out in ecx, four stack arguments; ret 0x10; returns out) */
uint32_t *CC_THISCALL S4R_FillStepSpanFromTables_505590(uint32_t *out, uint32_t first, uint32_t second, uint32_t secondIndex, uint32_t radius)
{
    out[0] = first;
    out[1] = second;
    const uint32_t clampedRadius = radius < kLastStepClampLimit ? radius : kLastStepClampValue;
    out[2] = StrideWordAt(kLastStepTableAddress, clampedRadius);
    out[3] = StrideWordAt(kSecondTableAddress, secondIndex);
    return out;
}

} // namespace game::ai

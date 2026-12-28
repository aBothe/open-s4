/*
 * EcoWordStores.cpp - the two stores of EcoWordStores.hpp (EconomyAI.dll). The thunks at the bottom keep the calling
 * conventions and ret N of the original entries.
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoWordStores.hpp"

namespace engine {
namespace economyai {

namespace {

/* the object of StoreWordPlusAddendAtOffsetFourteen has no type: its two words are addressed by byte offset */
constexpr uintptr_t kSourceWordOffset = 0x0C;
constexpr uintptr_t kResultWordOffset = 0x14;

} /* namespace */

/* 0x19801F40 (stdcall, two stack arguments; ret 8; eax = value):
 *   mov ecx,[esp+4]; mov eax,[esp+8]; mov [ecx],eax; ret 8 */
uint32_t StoreDwordThroughPointer(uint32_t *target, uint32_t value)
{
    *target = value;
    return value;
}

/* 0x19801F30 (thiscall, two stack arguments, the first is not read; ret 8; eax = the sum):
 *   mov eax,[ecx+0xC]; mov edx,[esp+8]; add eax,edx; mov [ecx+0x14],eax; ret 8 */
uint32_t StoreWordPlusAddendAtOffsetFourteen(uint8_t *object, uint32_t unusedArgument, uint32_t addend)
{
    (void)unusedArgument;
    const uint32_t sum = *reinterpret_cast<uint32_t *>(object + kSourceWordOffset) + addend;
    *reinterpret_cast<uint32_t *>(object + kResultWordOffset) = sum;
    return sum;
}

/* ---- thunks: original calling convention and ret N ---- */

/* 0x19801F40 thunk: stdcall, ret 8 */
uint32_t CC_STDCALL S4R_StoreDwordThroughPointer(uint32_t *target, uint32_t value)
{
    uint32_t result = StoreDwordThroughPointer(target, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x19801F30 thunk: thiscall, ret 8 */
uint32_t CC_THISCALL S4R_StoreWordPlusAddendAtOffsetFourteen(uint8_t *object, uint32_t unusedArgument, uint32_t addend)
{
    uint32_t result = StoreWordPlusAddendAtOffsetFourteen(object, unusedArgument, addend);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */

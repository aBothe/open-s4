/*
 * EcoWordStores.hpp - two small stores of EconomyAI.dll whose owning class is not known (no caller inside the DLL): 0x19801F40
 * stores one dword through a pointer, 0x19801F30 stores the sum of a dword and an argument into a second object. The names
 * describe the stores only; the owners are guesses. Free functions, no types.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOWORDSTORES_HPP
#define S4R_ENGINE_ECONOMYAI_ECOWORDSTORES_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace economyai {

/* 0x19801F40 (stdcall, two stack arguments: target, value; ret 8; eax = value): *target = value */
uint32_t StoreDwordThroughPointer(uint32_t *target, uint32_t value);

/* 0x19801F30 (thiscall, two stack arguments, the first one unused; ret 8; eax = the sum):
 * [object + 0x14] = [object + 0x0C] + addend */
uint32_t StoreWordPlusAddendAtOffsetFourteen(uint8_t *object, uint32_t unusedArgument, uint32_t addend);

/* hook thunks: keep the calling convention and the ret N of each original entry */
uint32_t CC_STDCALL S4R_StoreDwordThroughPointer(uint32_t *target, uint32_t value);
uint32_t CC_THISCALL S4R_StoreWordPlusAddendAtOffsetFourteen(uint8_t *object, uint32_t unusedArgument, uint32_t addend);

} /* namespace economyai */
} /* namespace engine */

#endif

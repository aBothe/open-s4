/*
 * EcoPartConstruction.hpp - the constructor of the four-word part object (0x19802970, not rebuilt yet; its vtable is 0x19816100,
 * a 0x1C-byte EcoListNode-derived object with the four words at +0x0C..+0x18). Called by address from the rebuilt functions.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPARTCONSTRUCTION_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPARTCONSTRUCTION_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace economyai {

/* 0x19802970 (thiscall, four stack arguments; ret 0x10; returns the object): the words go to +0x0C, +0x10, +0x14, +0x18 */
inline void *ConstructPart(void *block, int32_t firstWord, int32_t secondWord, int32_t thirdWord, int32_t fourthWord)
{
    return reinterpret_cast<void *(CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t)>(static_cast<uintptr_t>(0x19802970u))(
        block, firstWord, secondWord, thirdWord, fourthWord);
}

} /* namespace economyai */
} /* namespace engine */

#endif

/**
 * @file FillDwords.cpp
 * @brief util::FillDwordsFromPointer (FillDwords.hpp): stores one dword into a strided run; a null destination is skipped.
 */
#include "msvc6.h"
#include "util/FillDwords.hpp"

namespace util {

/* 0x496EE0 (stdcall; ret 0xc): if count == 0 return; loop: if destination != 0 then [destination] = [valuePointer];
 * destination += 4; count-- until zero. The loop advances the address with add (no pointer arithmetic on null). */
void FillDwordsFromPointer(uint32_t destination, uint32_t count, const uint32_t *valuePointer)
{
    uint32_t address = destination;
    for (uint32_t remaining = count; remaining != 0; --remaining) {
        if (address != 0) {
            *reinterpret_cast<uint32_t *>(address) = *valuePointer;
        }
        address += 4;
    }
}

} /* namespace util */

void CC_STDCALL S4R_FillDwords_496EE0(uint32_t destination, uint32_t count, const uint32_t *valuePointer)
{
    util::FillDwordsFromPointer(destination, count, valuePointer);
    S4R_NO_TAIL_JUMP();
}

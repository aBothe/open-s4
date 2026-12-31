/* EditingRandomSequence.hpp - the editor's pseudo random numbers: a linear congruential generator whose state is the two
 * globals 0x48ED50 (the seed) and 0x48ED54 (the number of draws). StartTickMeasurement (0x4267F0, info/TickMeasurement)
 * stores GetTickCount() in the seed and resets the draw count, so the seed starts from the clock. The multiplier
 * 0x6C078965 and the bit 16 / modulo use are read from the listings. */
#ifndef S4E_EDITING_EDITINGRANDOMSEQUENCE_HPP
#define S4E_EDITING_EDITINGRANDOMSEQUENCE_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace editing {

class RandomSequence {
public:
    /* 0x428610 (cdecl, no arguments; ret; returns eax = 0 or 1): one draw, bit 16 of the new seed. */
    static int32_t NextBit();

    /* 0x4285D0 (cdecl, one argument: the bound; ret; returns eax = the remainder): one draw, taken modulo the bound.
     * A bound of 0 is treated as 1 (the original tests ecx for zero before the draw). */
    static uint32_t NextBelow(uint32_t bound);

private:
    /* one draw: counts it and advances the seed; the caller reads the new seed */
    static uint32_t Advance();
    static uint32_t &Seed();
    static uint32_t &DrawCount();
};

int32_t CC_CDECL S4R_RandomSequence_NextBit();                  /* 0x428610 hook entry */
uint32_t CC_CDECL S4R_RandomSequence_NextBelow(uint32_t bound); /* 0x4285D0 hook entry */

} // namespace editing
} // namespace editor

#endif

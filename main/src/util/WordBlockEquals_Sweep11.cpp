/* util/WordBlockEquals_Sweep11.cpp - WordsEqual21 (0x50DE40), see WordBlockEquals_Sweep11.hpp. */
#include "msvc6.h"
#include "util/WordBlockEquals_Sweep11.hpp"

namespace util {

/* 0x50DE40 (cdecl, two stack arguments; plain ret; returns al = 1 when the 0x15 words are equal) */
bool WordsEqual21(const uint16_t *first, const uint16_t *second)
{
    for (uint32_t index = 0; index < 0x15u; ++index) {
        if (first[index] != second[index]) {
            return false;
        }
    }
    return true;
}

}

/* 0x50DE40 (cdecl, two stack arguments; plain ret; returns al) */
bool CC_CDECL S4R_WordsEqual21_50DE40(const uint16_t *first, const uint16_t *second)
{
    bool result = util::WordsEqual21(first, second);
    S4R_NO_TAIL_JUMP();
    return result;
}

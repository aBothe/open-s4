/**
 * @file IntegerSector.cpp
 * @brief util::IntegerSector (IntegerSector.hpp): the sector of an integer vector.
 */
#include "msvc6.h"
#include "util/IntegerSector.hpp"

namespace util {

/* 0x51BA40 (cdecl, two arguments: x, y; plain ret; returns eax). Listing: the zero test is on x | y; the flag is (x < 0 && y == 0) || y < 0,
   taken as an unsigned-wrapping negation of both values; the terms are signed compares (setle, setl). */
int32_t IntegerSector::Of(int32_t x, int32_t y)
{
    if (x == 0 && y == 0)
        return 0;

    const bool isMirrored = (x < 0 && y == 0) || y < 0;
    if (isMirrored) {
        x = static_cast<int32_t>(0u - static_cast<uint32_t>(x));
        y = static_cast<int32_t>(0u - static_cast<uint32_t>(y));
    }

    int32_t sector = isMirrored ? 3 : 0;
    if (x <= y)
        sector += 1;
    if (x <= 0)
        sector += 1;
    return sector;
}

} /* namespace util */

int32_t CC_CDECL S4R_IntegerSector_Of_51BA40(int32_t x, int32_t y)
{
    const int32_t sector = util::IntegerSector::Of(x, y);
    S4R_NO_TAIL_JUMP(); /* keeps the plain ret of this function */
    return sector;
}

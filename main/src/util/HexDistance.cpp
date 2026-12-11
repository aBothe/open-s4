/*
 * util/HexDistance.cpp - HexDistance (0x51BCA0), see HexDistance.hpp.
 */
#include "s4.h"
#include "util/HexDistance.hpp"

namespace util {

/* 0x51BCA0 (fastcall, dx in ecx, dy in edx; ret 0): the absolute values; the sum when the signs differ (the test of
   the sign bit of dx ^ dy), otherwise the larger of the two */
int HexDistance(int dx, int dy)
{
    int ax = dx < 0 ? -dx : dx;
    int ay = dy < 0 ? -dy : dy;
    if ((dx ^ dy) < 0)
        return ax + ay;
    return ax < ay ? ay : ax;
}

/* 0x51BBE0 (cdecl, two arguments; ret 0). The index is d1 * 4 + e * 2 + f, with d1 = (dx < -dy), e = (2 dx <= dy) and
   f = (dx <= 2 dy), all signed; the byte is read from the table at 0x5F8000. */
int HexDirection(int dx, int dy)
{
    int d1 = dx < -dy;
    int e = (2 * dx) <= dy;
    int f = dx <= (2 * dy);
    return *reinterpret_cast<const uint8_t *>(0x005F8000 + (d1 * 4 + e * 2 + f));
}

}

int CC_FASTCALL S4R_HexDistance(int dx, int dy) { return util::HexDistance(dx, dy); }
int CC_CDECL S4R_HexDirection(int dx, int dy) { return util::HexDirection(dx, dy); }

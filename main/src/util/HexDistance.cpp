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

}

int CC_FASTCALL S4R_HexDistance(int dx, int dy) { return util::HexDistance(dx, dy); }

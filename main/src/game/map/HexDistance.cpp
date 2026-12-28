/**
 * @file HexDistance.cpp
 * @brief game::map::HexDistance (0x51BCA0), game::map::HexDirection (0x51BBE0)
 * @details
 *   the hex distance of two x, y differences (the larger absolute value when the signs agree, the sum when they differ). HexDirection gives the direction of an offset as a byte of the eight-entry table at 0x5F8000 (three signed comparisons). Shared by many callers (not owned by the path search). Checked with the seed traces of romans1, vikings1 and mayans1 (the walk's callers, see CWalking_Walk.cpp).
 *   `game::map::HexSector` (0x51BAC0, cdecl, dx and dy; ret 0): a six-sector index of the offset, from the sum and the difference of
 *   dx and dy (the name is a guess). Checked: checkrets 0 mismatches; romans1 identical on every compared line; random-map runs through.
 */

/*
  * game/map/HexDistance.cpp - HexDistance (0x51BCA0), see HexDistance.hpp.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/map/HexDistance.hpp"

namespace game::map {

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
Heading HexDirection(int dx, int dy)
{
    int d1 = dx < -dy;
    int e = (2 * dx) <= dy;
    int f = dx <= (2 * dy);
    return static_cast<Heading>(*reinterpret_cast<const uint8_t *>(EXE_ADDRESS(0x005F8000) + (d1 * 4 + e * 2 + f)));
}

/* 0x51BAC0 (cdecl, two arguments; ret 0). With s = dx + dy and d = dx - dy: the flag is (s == 0 and d < 0) or s < 0; when
   it is set, d and s are negated. The result is (2d <= -s) + (2d <= s) + 3 * flag, all signed comparisons. */
int HexSector(int dx, int dy)
{
    int s = dx + dy;
    int d = dx - dy;
    const int flag = ((s == 0) && (d < 0)) || (s < 0) ? 1 : 0;
    if (flag) {
        d = -d;
        s = -s;
    }
    const int twice = 2 * d;
    return (twice <= -s ? 1 : 0) + (twice <= s ? 1 : 0) + 3 * flag;
}

}

int CC_FASTCALL S4R_HexDistance(int dx, int dy) { return game::map::HexDistance(dx, dy); }
int CC_CDECL S4R_HexDirection(int dx, int dy) { return static_cast<uint8_t>(game::map::HexDirection(dx, dy)); }
int CC_CDECL S4R_HexSector(int dx, int dy) { return game::map::HexSector(dx, dy); }

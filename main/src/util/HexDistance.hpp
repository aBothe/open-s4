/* util/HexDistance.hpp - the distance between two cells of the hexagonal grid from their x and y differences (0x51BCA0,
   thiscall-free: fastcall with the x difference in ecx and the y difference in edx; ret 0). Used by many callers of the game
   (the path search, the walking code, the distance tests), so it is shared, not owned by one class.
   Rule of the original: when the two differences have the same sign the result is the larger of their absolute values; when
   their signs differ it is the sum of the absolute values. */
#ifndef S4R_HEXDISTANCE_HPP
#define S4R_HEXDISTANCE_HPP

#include "msvc6.h"

namespace util {

/* 0x51BCA0 (fastcall, dx in ecx, dy in edx; ret 0) */
int HexDistance(int dx, int dy);

}

/* the hook entry (fastcall, dx in ecx, dy in edx) */
int CC_FASTCALL S4R_HexDistance(int dx, int dy);

#endif

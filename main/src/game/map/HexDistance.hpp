/* game/map/HexDistance.hpp - the distance between two cells of the hexagonal grid from their x and y differences (0x51BCA0,
   thiscall-free: fastcall with the x difference in ecx and the y difference in edx; ret 0). Used by many callers of the game
   (the path search, the walking code, the distance tests), so it is shared, not owned by one class.
   Rule of the original: when the two differences have the same sign the result is the larger of their absolute values; when
   their signs differ it is the sum of the absolute values. */
#ifndef S4R_HEXDISTANCE_HPP
#define S4R_HEXDISTANCE_HPP

#include "msvc6.h"
#include "game/map/Heading.hpp"

namespace game::map {

/* 0x51BCA0 (fastcall, dx in ecx, dy in edx; ret 0) */
int HexDistance(int dx, int dy);

/* 0x51BBE0 (cdecl, two arguments: dx, dy; ret 0): the direction of the offset (dx, dy) as a Heading (the table byte (the table at
   0x5F8000 has eight entries; the index is three signed comparisons of dx and dy, see HexDistance.cpp) */
Heading HexDirection(int dx, int dy);

/* 0x51BAC0 (cdecl, two arguments: dx, dy; ret 0): a sector index 0..5 of the offset (dx, dy), from the sums and the
   differences of dx and dy (the name is a guess from the use: the caller stores it as the settler's direction, see the
   source) */
int HexSector(int dx, int dy);

}

/* the hook entries (fastcall, dx in ecx, dy in edx; and cdecl) */
int CC_FASTCALL S4R_HexDistance(int dx, int dy);
int CC_CDECL S4R_HexDirection(int dx, int dy);
int CC_CDECL S4R_HexSector(int dx, int dy);

#endif

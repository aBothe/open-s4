/* game/simulation/ClaimNearestFlaggedInCellPair.hpp - 0x4BBCB0 (cdecl, seven arguments; ret 0): the nearest flagged object of
   the eco sector that two cells share, taken out of the sector. */
#pragma once

#include "msvc6.h"

namespace game::simulation {

class ObjectBase;

/* 0x4BBCB0 (cdecl, seven arguments; ret 0; returns eax: the object or null). mode 4 first tries FindNearestObject(1, 0x3C, arg2,
   x, y); when it finds an object, *out = 8 and that object is returned. Otherwise the cell words of (x, y) and (x2, y2) (the grid
   at 0x681DFC, width at 0x6829A8) select 20-byte records at 0x9040FC; their high words are object ids. When both ids are equal and
   not zero, the eco sector of the id (table 0x7798A4) gives NearestFlagged(1, x, y); a found id is removed from the sector
   (CEcoSector::Remove), *out = 1, and the object at that id (table 0x738A4C) is returned when its kind is Settler, else null.
   Returns null without writing *out when the pair does not match or nothing is flagged. The argument names are guesses. */
ObjectBase *ClaimNearestFlaggedInCellPair(int32_t mode, uint32_t arg2, uint32_t x, uint32_t y, uint32_t x2, uint32_t y2, uint32_t *out);

}

CC_CDECL void *S4R_ClaimNearestFlaggedInCellPair(int32_t mode, uint32_t arg2, uint32_t x, uint32_t y, uint32_t x2, uint32_t y2, uint32_t *out); /* 0x4BBCB0 (cdecl, ret 0) */

/* game/NearestObject.hpp - 0x4BB900 (cdecl, five arguments; ret 0): the nearest object of a cell's chain. The owner class and the
   names of the two tables (0x681DFC, cell words; 0x9040FC, 20-byte records) are not known yet, so they are used by address. */
#pragma once

#include "msvc6.h"

namespace game::simulation {

class ObjectBase;

/* 0x4BB900. mode 1: the first object is the id CSettlers::Instance().Lookup(arg3, arg2) and must have kind 1; any other mode: the
   first object is the id at 0x732058 + 2 * (arg2 + 6 * arg3) and must have kind 2 or 4. The chain runs through MovingEntity::nextSectorListId (+0x2A)
   of each object. An object is a candidate when the low word of its record at 0x9040FC (by its cell word) equals the one of the
   query cell (col + row * width, the width at 0x6829A8), its predicate (vtable slot 29) is true, and, for mode 1, bit 12 of
   field14 is set and the predicate is true again. The distance is game::map::HexDistance(col - x, row - y) from the object's
   position; the nearest wins (the first one on a tie is kept, initial best 0xFFFF). Returns the object of the best id, or null. */
ObjectBase *FindNearestObject(int mode, uint32_t arg2, uint32_t arg3, int col, int row);

}

CC_CDECL void *S4R_FindNearestObject(int mode, uint32_t arg2, uint32_t arg3, int col, int row);

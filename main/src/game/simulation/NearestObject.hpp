/* game/simulation/NearestObject.hpp - 0x4BB900 (cdecl, five arguments; ret 0): the nearest object of a cell's chain. The owner class and the
   cell words at 0x681DFC index the TileRecords. */
#pragma once

#include "msvc6.h"

namespace game::simulation {

class ObjectBase;

/* 0x4BB900. mode 1: the first object is the id CSettlers::Instance().Lookup(player, kind) and must have kind 1; any other mode: the
   first object is the id at 0x732058 + 2 * (kind + 6 * player) and must have kind 2 or 4. The chain runs through MovingEntity::nextListId (+0x2A)
   of each object. An object is a candidate when the sector of its TileRecord (by its cell word) equals the one of the
   query cell (col + row * width, the width at 0x6829A8), its predicate (vtable slot 29) is true, and, for mode 1, bit 12 of
   field14 is set and the predicate is true again. The distance is game::map::HexDistance(col - x, row - y) from the object's
   position; the nearest wins (the first one on a tie is kept, initial best 0xFFFF). Returns the object of the best id, or null. */
ObjectBase *FindNearestObject(int mode, uint32_t kind, uint32_t player, int col, int row);

}

CC_CDECL void *S4R_FindNearestObject(int mode, uint32_t kind, uint32_t player, int col, int row);

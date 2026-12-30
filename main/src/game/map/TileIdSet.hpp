/* game/map/TileIdSet.hpp - a small set of 32-bit ids used by the tiling code (the owner is not named yet; the class name is a
   guess after its job). Layout as read from 0x51E9F0 (Reset) and 0x51EA00 (Contains): the count at +0, one value at +4 that
   Reset stores and no reader here uses, and the ids from +8 on, one dword each, with room for count entries. */
#pragma once

#include "msvc6.h"

namespace game::map {

class TileIdSet {
public:
    /* 0x51E9F0 (thiscall, one stack argument; ret 4): empties the set and stores the argument at +4. */
    void Reset(uint32_t value);

    /* 0x51EA00 (thiscall, one stack argument; ret 4; bool): true when one of the ids equals the argument. The original scans
       from the last id down to the first; the result does not depend on the order. */
    bool Contains(uint32_t id);

    /* Not a function of its own: the append that 0x51FB90 (the tile walk) does inline. Stores id after the others, count + 1. */
    void Add(uint32_t id);

    /* The layout fields are public so the offset checks below can name them. */
    uint32_t count_;
    uint32_t value_;
    uint32_t ids_[];
};

static_assert(offsetof(TileIdSet, count_) == 0, "TileIdSet::count_ must sit at +0");
static_assert(offsetof(TileIdSet, value_) == 4, "TileIdSet::value_ must sit at +4");
static_assert(offsetof(TileIdSet, ids_) == 8, "TileIdSet::ids_ must sit at +8");

}

CC_THISCALL void S4R_TileIdSet_Reset(void *self, uint32_t value);
CC_THISCALL bool S4R_TileIdSet_Contains(void *self, uint32_t id);

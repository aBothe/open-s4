/* game/map/TileIdSet.cpp - see the header. The ids follow the count and the value (+8); the array is not a member because its
   length is the count at run time. */
#include "s4.h"
#include "game/map/TileIdSet.hpp"

namespace game::map {

/* 0x51E9F0 (thiscall, one stack argument; ret 4) */
void TileIdSet::Reset(uint32_t value)
{
    count_ = 0;
    value_ = value;
}

/* 0x51EA00 (thiscall, one stack argument; ret 4; bool). When the count is 0 the original returns false before the loop. */
bool TileIdSet::Contains(uint32_t id)
{
    uint32_t *ids = Ids();
    for (uint32_t i = count_; i > 0; --i)
    {
        if (ids[i - 1] == id)
            return true;
    }
    return false;
}

/* inline in 0x51FB90 (see the header) */
void TileIdSet::Add(uint32_t id)
{
    Ids()[count_] = id;
    ++count_;
}

uint32_t *TileIdSet::Ids()
{
    return reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 8);
}

}

CC_THISCALL void S4R_TileIdSet_Reset(void *self, uint32_t value)
{
    static_cast<game::map::TileIdSet *>(self)->Reset(value);
}

CC_THISCALL bool S4R_TileIdSet_Contains(void *self, uint32_t id)
{
    return static_cast<game::map::TileIdSet *>(self)->Contains(id);
}

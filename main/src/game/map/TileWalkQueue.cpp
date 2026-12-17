/* game/map/TileWalkQueue.cpp - see TileWalkQueue.hpp */
#include "s4.h"
#include "game/map/TileWalkQueue.hpp"

namespace game::map {

/* 0x51FAC0 (thiscall, no stack arguments; returns this) */
TileWalkQueue *TileWalkQueue::Reset()
{
    count_ = 0;
    uint32_t *slots = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xD);
    for (uint32_t i = 0; i < 0x90; ++i)
        slots[i] = 0xFFFFFFFFu;
    return this;
}

/* 0x51FB80 (cdecl, no arguments) */
TileWalkQueue *TileWalkQueue::ResetInstance()
{
    return Instance()->Reset();
}

} // namespace game::map

CC_THISCALL game::map::TileWalkQueue *S4R_TileWalkQueue_Reset(void *self)
{
    return static_cast<game::map::TileWalkQueue *>(self)->Reset();
}

CC_CDECL game::map::TileWalkQueue *S4R_TileWalkQueue_ResetInstance()
{
    return game::map::TileWalkQueue::ResetInstance();
}

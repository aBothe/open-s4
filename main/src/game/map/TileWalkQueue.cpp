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

/* 0x51FAE0 (thiscall, two stack arguments; ret 8) */
void TileWalkQueue::Push(uint32_t a, uint32_t b)
{
    const uint32_t blockA = (a & 0xFFFFFFF0u) - 1;   /* eax: (a & ~0xF) - 1, the and on al keeps the other bytes of a */
    const uint32_t blockB = (b & 0xFFFFFFF0u) - 1;   /* edx */
    key_ = (blockB << 16) + blockA;
    const uint32_t width = GAME_VAR(uint32_t, 0x009A4134u);
    cell_ = width * blockB + blockA;
    local_ = (b - blockB) * 32u - blockA + a;
    /* the slot at +0xD + 4 * count gets -1; the count moves on, and goes back to zero after 0x90 entries */
    const uint32_t count = count_;
    uint32_t *slots = reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0xD);
    slots[count] = 0xFFFFFFFFu;
    count_ = count >= 0x8Fu ? 0 : static_cast<uint8_t>(count + 1);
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

CC_THISCALL void S4R_TileWalkQueue_Push(void *self, uint32_t a, uint32_t b)
{
    static_cast<game::map::TileWalkQueue *>(self)->Push(a, b);
}

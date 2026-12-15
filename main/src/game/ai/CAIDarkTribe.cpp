/**
 * @file CAIDarkTribe.cpp
 * @brief CAIDarkTribe (namespace game::ai, vtable 0x5F5790): the stand-alone checks of the owner object.
 * @details
 *   Slot 4 (0x4FF3B0, stdcall with the object and a kind; ret 8): for kind 0x31 the object's two dwords at +0x2078 (start)
 *   and +0x207C (end) give a difference; the result is true when that difference, with its two low bits cleared, is above 0.
 *   For any other kind, or when the start is 0, the result is false.
 */

/* game/ai/CAIDarkTribe.cpp - CAIDarkTribe: slot 4 */
#include "s4.h"
#include "game/ai/CAIDarkTribe.hpp"

/* 0x4FF3B0 */
bool CC_STDCALL S4R_CAIDarkTribe_Slot4(void *self, uint32_t kind)
{
    if (kind != 0x31)
        return false;
    int32_t start = *reinterpret_cast<int32_t *>(static_cast<uint8_t *>(self) + 0x2078);
    if (start == 0)
        return false;
    int32_t diff = *reinterpret_cast<int32_t *>(static_cast<uint8_t *>(self) + 0x207C) - start;
    return (diff & ~3) > 0;
}

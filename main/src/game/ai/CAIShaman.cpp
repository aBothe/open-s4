/**
 * @file CAIShaman.cpp
 * @brief CAIShaman (namespace game::ai): the search by mask (slot 1, 0x514360)
 * @details
 *   0x514360 (thiscall, the object is not read; four stack arguments, ret 0x10): the mask of the kind (the dword table at
 *   0x807724, index = kind) is looked up; the search 0x51D1E0 is called with (*x, *y, radius, mask, &result), where result
 *   starts at -1. When the search returns more than 0, *x becomes the low word of the result, *y its high word (signed),
 *   and the function returns true; otherwise it returns false and leaves *x and *y as they were.
 *   0x51D1E0 is not rebuilt (cdecl, five arguments).
 */

/* game/ai/CAIShaman.cpp - CAIShaman: the search by mask (slot 1) */
#include "s4.h"
#include "game/ai/CAIShaman.hpp"

namespace {

/* the search mask of each kind (a dword table, index = kind) */
#define AI_SHAMAN_MASK_TABLE   ((const uint32_t *)0x00807724)
/* the search (cdecl, five arguments: x, y, radius, mask, &result; returns the count, > 0 when it found something) */
#define FUN_0051D1E0_Search    ((int32_t (CC_CDECL *)(int32_t, int32_t, uint32_t, uint32_t, int32_t *))0x0051D1E0)

} /* namespace */

/* 0x514360 */
bool CC_THISCALL S4R_CAIShaman_SearchByMask(void *self, uint32_t kind, uint32_t radius, int32_t *x, int32_t *y)
{
    (void)self;
    int32_t result = -1;
    int32_t count = FUN_0051D1E0_Search(*x, *y, radius, AI_SHAMAN_MASK_TABLE[kind], &result);
    if (count <= 0)
        return false;
    *x = static_cast<int32_t>(static_cast<uint32_t>(result) & 0xFFFF);
    *y = result >> 16;
    return true;
}

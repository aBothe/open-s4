/* game/CMapCheck.cpp - the key hash (0x4F0510) and slot 0 (0x4F04E0), see game/CMapCheck.hpp */
#include "s4.h"
#include "game/CMapCheck.hpp"

/* 0x4F0510: the bit fields of the five arguments are packed into a key; the result keeps the upper
 * half of a mixed value and the first argument in the lower half */
uint32_t CC_CDECL CMapCheck::KeyHash(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    uint32_t key = ((a5 & 0x3f) << 2) | (a4 & 3);
    /* cdq/sar 6 on (arg3 - 0x100): a truncating signed divide by 64 */
    int32_t  q = ((int32_t)a3 - 0x100) / 64;
    key = (key << 4) | ((uint32_t)q & 0xf);
    key = (key << 3) | ((a2 - 1) & 7);
    uint32_t mixed = ((key * 3u) << 16) ^ 0x23570000u;
    return (mixed & 0xffff0000u) ^ a1;
}

/* 0x4F04E0 (slot 0): the same five arguments in the same order, cleaned up by the callee */
uint32_t CC_STDCALL CMapCheck::KeyHashSlot0(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5)
{
    return KeyHash(a1, a2, a3, a4, a5);
}

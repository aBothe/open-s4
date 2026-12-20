/**
 * @file TileRecord_CopyWordBlock.cpp
 * @brief TileRecord::CopyWordBlock (0x51EDF0), cdecl, two arguments, ret 0; namespace game::map.
 */
#include "s4.h"
#include "game/map/TileRecord.hpp"

#include <string.h>

namespace game::map {

/* 0x51EDF0 (cdecl, two arguments: the word-pool indices dst and src; ret 0): CopyWordBlock. The block length is the first byte of
   the source block plus its low bit plus two (in words); the copy moves that many words in whole dwords to the destination and marks
   the source dwords 0xFF00FF00. The record TileRecord::At(dst[1]) then gets the destination as its word block (dst[1] is read after
   the copy). The length stays in eax: both callers (0x51EF39 and 0x51F007, the pool compaction) read it as the number of words moved. */
uint32_t TileRecord::CopyWordBlock(uint32_t dstIndex, uint32_t srcIndex)
{
    uint8_t *dst = reinterpret_cast<uint8_t *>(WordPool() + dstIndex);
    uint8_t *src = reinterpret_cast<uint8_t *>(WordPool() + srcIndex);

    const uint32_t firstByte = *src;
    const uint32_t length = firstByte + (firstByte & 1u) + 2u;
    const int32_t count = static_cast<int32_t>(length) >> 1;
    for (int32_t i = 0; i < count; ++i) {
        uint32_t word;
        memcpy(&word, src + 4 * i, 4);
        memcpy(dst + 4 * i, &word, 4);
        const uint32_t mark = 0xFF00FF00u;
        memcpy(src + 4 * i, &mark, 4);
    }

    const uint16_t *dstWords = reinterpret_cast<const uint16_t *>(dst);
    TileRecord::At(dstWords[1]).SetWords(reinterpret_cast<uint16_t *>(dst));
    return length;
}

} /* namespace game::map */

uint32_t CC_CDECL S4R_TileRecord_CopyWordBlock(uint32_t dstIndex, uint32_t srcIndex)
{
    const uint32_t length = game::map::TileRecord::CopyWordBlock(dstIndex, srcIndex);
    S4R_NO_TAIL_JUMP();
    return length;
}

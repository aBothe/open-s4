/**
 * @file CJobRecord.cpp
 * @brief CJobRecord (guess, no RTTI: the 0x18-byte record of the gate's list)
 * @details
 *   `src/game/jobs/CJobRecord.cpp` (with `CJobRecord.hpp`)
 *   `CJobRecord::CopyFrom` (0x4672F0): copies the first 0x16 bytes. The rebuilt list insert copies the whole struct, which differs only in the two pad bytes.
 */

/* game/jobs/CJobRecord.cpp - CJobRecord::CopyFrom (0x4672F0): copies the first 0x16 bytes of the record (the two pad bytes
   stay as they are, as the original does). */
#include "msvc6.h"
#include "game/jobs/CJobRecord.hpp"

namespace game::jobs {

/* 0x4672F0 (cdecl, two arguments; ret 0): a null destination does nothing */
void CJobRecord::CopyFrom(CJobRecord *dst, const CJobRecord *src)
{
    if (dst == nullptr)
        return;
    dst->kind     = src->kind;
    dst->word     = src->word;
    dst->weight   = src->weight;
    dst->index    = src->index;
    dst->reserved = src->reserved;
    dst->flagA    = src->flagA;
    dst->flagB    = src->flagB;
}

}

void CC_CDECL S4R_CJobRecord_CopyFrom(game::jobs::CJobRecord *dst, const game::jobs::CJobRecord *src)
{
    game::jobs::CJobRecord::CopyFrom(dst, src);
}

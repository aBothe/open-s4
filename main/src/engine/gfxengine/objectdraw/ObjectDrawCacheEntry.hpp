/*
 * ObjectDrawCacheEntry.hpp - GfxEngine.dll 0x18C0AC40, one of the helpers of the hardware object draws (its direct
 * callers in the listings are 0x18C08C50, 0x18C09230, 0x18C0BCB0 (two sites) and 0x18C11BB0 (two sites)). The class
 * name is a GUESS: the draw finds the cache entry of a
 * picture by its key (FindKey), adds one when there is none (AddEntry, Flush when the cache is full), renders the
 * record into the locked cache surface (a scaled pass when the flag 0x40 is set and OffsetScale is below the size
 * limit, otherwise a raw pass) and records the draw (GfxRecordTable::Append). When the key is already in the cache it
 * only appends the record. The names of the arguments are GUESSES. See ObjectDrawCacheEntry.cpp for the branches.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWCACHEENTRY_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWCACHEENTRY_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawCacheEntry {
public:
    /* 0x18C0AC40 (cdecl, eleven stack arguments, the caller pops them, no result). Argument names are GUESSES:
     *   key         the cache key of the picture (FindKey; also stored in the key table on a new entry)
     *   rowBuf      the 256-pixel source row (the stream's colour codes index it)
     *   stream      the record stream
     *   cols, rows  the record's columns and rows (indexes of the size table in the picture pass)
     *   x, y        the position of the entry (floats: their bits go to Append)
     *   recordKey   the key of the record (AddEntry's key and Append's argument 1)
     *   entryFlag   AddEntry's flag and Append's argument 6 (flagD)
     *   drawFlags   bit 0x40 selects the scaled pass; bit 0x10 is added and passed to Append
     *   recordFlag  Append's argument 8 (flagC) */
    static void CC_CDECL Run(uint32_t key, uint16_t *rowBuf, const uint8_t *stream, int32_t cols, int32_t rows,
                             float x, float y, uint32_t recordKey, uint8_t entryFlag, uint8_t drawFlags,
                             uint8_t recordFlag);
};

} /* namespace engine::gfxengine::objectdraw */

#endif

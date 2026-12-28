/*
 * GfxRecordTable.hpp - the 16-byte record table at 0x18C60F28 (GfxEngine.dll) with its count at 0x18C40E58.
 *
 * GUESS: the name comes from its use (records appended one after the other, flushed when full); the original has no
 * name for it. When the count reaches kCapacity the table is flushed (Flush, 0x18C0C320).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXRECORDTABLE_HPP
#define S4R_ENGINE_GFXENGINE_GFXRECORDTABLE_HPP

#include "engine/gfxengine/GfxConstants.hpp"
#include <stddef.h>
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxRecord {
    uint32_t x;          /* +0x0 (first argument) */
    uint32_t y;          /* +0x4 */
    uint32_t z;          /* +0x8 */
    uint8_t managerIndex; /* +0xC (argument 4): index into device->cacheManagers or pictureManagers (Flush) */
    uint8_t recordId;     /* +0xD (argument 5): the entry number passed to AddRecord (Flush) */
    uint8_t fraction;     /* +0xE (argument 8): the fraction of a picture record (Flush) */
    uint8_t flags;        /* +0xF (arguments 6 | 7): the bits Flush tests (0x08 point, 0x10 picture, 0x40 slow) */
};

static_assert(sizeof(GfxRecord) == 0x10, "GfxRecord is 16 bytes");

class GfxRecordTable {
public:
    static const int32_t kCapacity = 0x4E0;

    static inline GfxRecord s_table[kCapacity] = {};   /* 0x18C60F28 */
    static inline int32_t s_count = 0;                   /* 0x18C40E58 */
    static inline uint8_t s_flushedFlag = 0;             /* 0x18C60F04 */
    static GfxRecord *Table() { return s_table; }
    static int32_t &Count() { return s_count; }
    /* 0x18C60F04: a flag that Flush and Clear reset to 0 with the count (its meaning is a GUESS) */
    static uint8_t &FlushedFlag() { return s_flushedFlag; }
    /* 0x18C331BC: the float the picture records compare the triangle scale with (the name is a GUESS) */
    static const float &PictureSizeLimit() { return constants::kPictureSizeLimit; }

    /* 0x18C0C510 (cdecl, ret 0; the jmp to 0x18C0C320 when full is a tail call): appends one record and flushes when
     * the table is full. The argument names follow the original's stack offsets (the first is at [esp+4]). */
    static void Append(uint32_t colour, uint32_t xBits, uint32_t yBits, uint8_t managerIndex, uint8_t recordId, uint8_t flagDBits, uint8_t flagDExtraBits,
                       uint8_t fraction);

    /* not in the original: a record of a GfxSpriteAtlas entry, drawn like a picture record */
    static void AppendAtlas(uint32_t color, uint32_t x, uint32_t y, int32_t entry, uint8_t flagD, uint8_t fraction);
    static constexpr uint8_t kAtlasManager = 2; /* managerIndex of such a record */
    static inline uint16_t s_atlasEntries[kCapacity] = {};

    /* 0x18C0C320 (cdecl, plain ret 0): sets the texture filters of the object device from the records, adds each record
     * to its cache manager (a picture manager when flagD has 0x10), then clears the managers and the table */
    static void Flush();

    /* 0x18C0C310 (cdecl, ret 0): clears the flag byte at 0x18C60F04 (its name is not known) and the count; returns 0 in eax */
    static uint32_t Clear();
};

/* hook entry of 0x18C0C310 (cdecl, no arguments, returns 0) */
uint32_t CC_CDECL S4R_GfxRecordTable_Clear();

/* hook entry of 0x18C0C320 (cdecl, no arguments) */
void CC_CDECL S4R_GfxRecordTable_Flush();

/* hook entry of 0x18C0C510 (cdecl, 8 arguments) */
void CC_CDECL S4R_GfxRecordTable_Append(uint32_t colour, uint32_t xBits, uint32_t yBits, uint8_t managerIndex, uint8_t recordId, uint8_t flagDBits,
                                        uint8_t flagDExtraBits, uint8_t fraction);

} // namespace engine::gfxengine

#endif

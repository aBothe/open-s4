/*
 * ObjectRecord.hpp - what DrawObjects reads of an object's draw record (the game's S4R_GfxObjectInfo, and the extra list).
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_OBJECTRECORD_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_OBJECTRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "engine/gfxengine/drawobjects/ObjectRecordEntry.hpp"

namespace engine::gfxengine::drawobjects {

/* GUESS: the names */
struct ObjectRecord {
    uint32_t stream;     /* +0 */
    uint32_t data;       /* +4 */
    uint8_t unknown008[4];
    uint32_t unknown00C; /* +0x0C cleared with a queued record */
    uint8_t unknown010[4];
    uint8_t unknown014;  /* +0x14 cleared with a queued record */
    uint8_t unknown015;  /* +0x15 cleared with a queued record */
    uint8_t unknown016;  /* +0x16 cleared with a queued record and for a top or resource draw */
    uint8_t unknown017;
    int32_t scaleX;      /* +0x18 scaled into the x of the variant -1 draw */
    int32_t scaleY;      /* +0x1C scaled into the y of the variant -1 draw */
    uint32_t plainStreams20[4];    /* +0x20 pictures drawn at the record's position */
    uint32_t queuedStream;         /* +0x30 goes into the draw queue */
    uint32_t plainStreams34[5];    /* +0x34 */
    uint32_t lastStream;           /* +0x48 drawn after pairStream */
    uint32_t lastRow;              /* +0x4C */
    uint32_t pairStream;           /* +0x50 at scaleX / scaleY */
    uint32_t pairRow;              /* +0x54 */
    uint32_t firstStream;          /* +0x58 */
    uint32_t mode;                 /* +0x5C the draw mode (low word); cleared with a queued record */
    uint8_t unknown060[8];
    ObjectRecordEntry cacheEntries[6]; /* +0x68 drawn through the sprite cache */
    ObjectRecordEntry shortEntries[21]; /* +0xC8 pictures with a 4-byte header */
    ObjectRecordEntry entries[10];      /* +0x218 */
    float x;             /* +0x2B8 (extra list only) */
    float y;             /* +0x2BC (extra list only) */
    int32_t cellOffset;  /* +0x2C0 (extra list only): cells from the start of the row */
    uint8_t unknown2C4[4];
    uint8_t kind;        /* +0x2C8 */
    uint8_t level;       /* +0x2C9 */
    uint8_t visible;     /* +0x2CA */
    uint8_t unknown2CB;  /* +0x2CB */
    uint8_t lift;        /* +0x2CC */
    int8_t variant;      /* +0x2CD */

    static ObjectRecord *FromWord(uint32_t word) { return reinterpret_cast<ObjectRecord *>(static_cast<uintptr_t>(word)); }
};
static_assert(offsetof(ObjectRecord, unknown00C) == 0x0C, "ObjectRecord::unknown00C");
static_assert(offsetof(ObjectRecord, unknown016) == 0x16, "ObjectRecord::unknown016");
static_assert(offsetof(ObjectRecord, scaleX) == 0x18, "ObjectRecord::scaleX");
static_assert(offsetof(ObjectRecord, mode) == 0x5C, "ObjectRecord::mode");
static_assert(offsetof(ObjectRecord, cacheEntries) == 0x68, "ObjectRecord::cacheEntries");
static_assert(offsetof(ObjectRecord, shortEntries) == 0xC8, "ObjectRecord::shortEntries");
static_assert(offsetof(ObjectRecord, entries) == 0x218, "ObjectRecord::entries");
static_assert(offsetof(ObjectRecord, visible) == 0x2CA, "ObjectRecord::visible");
static_assert(sizeof(ObjectRecord) == 0x2D0, "ObjectRecord size");
static_assert(offsetof(ObjectRecord, x) == 0x2B8, "ObjectRecord::x");
static_assert(offsetof(ObjectRecord, kind) == 0x2C8, "ObjectRecord::kind");
static_assert(offsetof(ObjectRecord, variant) == 0x2CD, "ObjectRecord::variant");

} /* namespace engine::gfxengine::drawobjects */

#endif

/*
 * RandomMapParams.hpp - the 0x2E-dword parameter block that InitRandomMap (0x1A8031A0) and CreatePreview read.
 * Layout as the listing reads it: +0x00 unknown, +0x04 Seed (the random seed of the map), +0x0C Extent (the field
 * extent; the generator adds 9 to it), +0x10 Divisor (byte, stored in MapGenPath::Divisor), +0x14 Mode (dword, the
 * flag bits 1 and 2 are read by CreatePreview), +0x20 PointCount (byte), +0x24 Flags (byte), and the entry table from
 * +0x2C: 16-byte entries (Key dword, Kind byte; the generator uses Kind & 1). Names are guesses from the listings.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_RANDOMMAPPARAMS_HPP
#define S4R_ENGINE_MAPGENERATOR_RANDOMMAPPARAMS_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace mapgenerator {

struct RandomMapParams {
    /* one record of the entry table at +0x2C; the generator passes Key and (Kind & 1) to MapGenRecord::Construct */
    struct Entry {
        int32_t Key;     /* +0 */
        uint8_t Kind;    /* +4 */
        uint8_t Unk5[11]; /* +5..+0xF */
    };

    uint32_t Unknown00;   /* +0x00 */
    uint32_t Seed;        /* +0x04: the random seed (dword 1 of the block) */
    uint32_t Unknown08;   /* +0x08 */
    int32_t  Extent;      /* +0x0C */
    uint8_t  Divisor;     /* +0x10 */
    uint8_t  Unk11[3];    /* +0x11..+0x13 */
    int32_t  Mode;        /* +0x14 */
    uint8_t  Unk18[8];    /* +0x18..+0x1F */
    uint8_t  PointCount;  /* +0x20 */
    uint8_t  Unk21[3];    /* +0x21..+0x23 */
    uint8_t  Flags;       /* +0x24 */
    uint8_t  Unk25[7];    /* +0x25..+0x2B */
    Entry    Entries[8];  /* +0x2C..+0xAB */
    uint32_t Tail[3];     /* +0xAC..+0xB7: the block is 0x2E dwords */
};

static_assert(offsetof(RandomMapParams, Seed) == 0x04, "RandomMapParams::Seed");
static_assert(offsetof(RandomMapParams, Extent) == 0x0C, "RandomMapParams::Extent");
static_assert(offsetof(RandomMapParams, Divisor) == 0x10, "RandomMapParams::Divisor");
static_assert(offsetof(RandomMapParams, Mode) == 0x14, "RandomMapParams::Mode");
static_assert(offsetof(RandomMapParams, PointCount) == 0x20, "RandomMapParams::PointCount");
static_assert(offsetof(RandomMapParams, Flags) == 0x24, "RandomMapParams::Flags");
static_assert(offsetof(RandomMapParams, Entries) == 0x2C, "RandomMapParams::Entries");
static_assert(sizeof(RandomMapParams::Entry) == 0x10, "RandomMapParams::Entry size");
static_assert(sizeof(RandomMapParams) == 0x2E * 4, "RandomMapParams size");

} // namespace mapgenerator
} // namespace engine

#endif

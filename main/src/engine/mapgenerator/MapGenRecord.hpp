/*
 * MapGenRecord.hpp - a 0x20-byte record of MapGenerator.dll: six zeroed words, a key word at +0x18 and a kind byte at +0x1C.
 * The owner is not identified yet; the field names are guesses from the constructor 0x1A8069D0.
 */
#ifndef S4R_ENGINE_MAPGENERATOR_MAPGENRECORD_HPP
#define S4R_ENGINE_MAPGENERATOR_MAPGENRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine {
namespace mapgenerator {

class MapGenRecord {
public:
    /* 0x1A8069D0 (thiscall, ret 8): zeroes +0x00..+0x14, stores key at +0x18 and kind (a byte) at +0x1C; returns this */
    MapGenRecord *Construct(int32_t key, uint8_t kind);

    int32_t Words[6]; /* +0x00 .. +0x14, zeroed by the constructor */
    int32_t Key;      /* +0x18 */
    uint8_t Kind;     /* +0x1C */
};

static_assert(offsetof(MapGenRecord, Words) == 0x00, "MapGenRecord::Words");
static_assert(offsetof(MapGenRecord, Key) == 0x18, "MapGenRecord::Key");
static_assert(offsetof(MapGenRecord, Kind) == 0x1C, "MapGenRecord::Kind");
static_assert(sizeof(MapGenRecord) == 0x20, "MapGenRecord size");

} /* namespace mapgenerator */
} /* namespace engine */

/* hook thunk (the replacement installed at 0x1A8069D0) */
engine::mapgenerator::MapGenRecord *CC_THISCALL MapGenHook_MapGenRecord_Construct(engine::mapgenerator::MapGenRecord *self, int32_t key, uint8_t kind);

#endif

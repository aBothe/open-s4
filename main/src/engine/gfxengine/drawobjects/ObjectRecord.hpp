/*
 * ObjectRecord.hpp - what DrawObjects reads of an object's draw record (the game's S4R_GfxObjectInfo, and the extra list).
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_OBJECTRECORD_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_OBJECTRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::drawobjects {

/* GUESS: the names */
struct ObjectRecord {
    uint32_t stream;     /* +0 */
    uint32_t data;       /* +4 */
    uint8_t unknown008[0x2B8 - 8];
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
};
static_assert(offsetof(ObjectRecord, x) == 0x2B8, "ObjectRecord::x");
static_assert(offsetof(ObjectRecord, kind) == 0x2C8, "ObjectRecord::kind");
static_assert(offsetof(ObjectRecord, variant) == 0x2CD, "ObjectRecord::variant");

} /* namespace engine::gfxengine::drawobjects */

#endif

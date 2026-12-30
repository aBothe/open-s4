/*
 * ObjectRecordEntry.hpp - ObjectRecordEntry: one positioned picture of an ObjectRecord (the arrays at +0x68, +0xC8 and
 * +0x218).
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_OBJECTRECORDENTRY_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_OBJECTRECORDENTRY_HPP

#include <stdint.h>

namespace engine::gfxengine::drawobjects {

/* GUESS: the names */
struct ObjectRecordEntry {
    uint32_t stream; /* +0 the picture record; 0 = none */
    uint32_t row;    /* +4 its palette row */
    int32_t x;       /* +8 */
    int32_t y;       /* +0x0C */
};
static_assert(sizeof(ObjectRecordEntry) == 0x10, "ObjectRecordEntry size");

} /* namespace engine::gfxengine::drawobjects */

#endif

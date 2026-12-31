/* ObjectRecord.hpp - one 20-byte entry of the editor's object list (the list allocates them with stride 0x14, see
 * ObjectRecordList). Only x, y, kind, placed and footprint are read by the ported functions; the other names are guesses
 * from the listings. Layout is checked by the static_asserts below. */
#ifndef EDITOR_OBJECTS_OBJECTRECORD_HPP
#define EDITOR_OBJECTS_OBJECTRECORD_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor {
namespace objects {

struct ObjectRecord {
    uint16_t x;           /* +0 map column (word) */
    uint16_t y;           /* +2 map row (word) */
    uint8_t variant;      /* +4 guess: a sub-kind; a range of it is tested by ObjectRecordList::HasRecordVariantFrom80To82 */
    uint8_t kind;         /* +5 object kind: the index that the catalog lookup 0x424B10 is given */
    uint8_t placed;       /* +6 nonzero when footprint holds data; zero means the footprint is the default {1, 0, ...} */
    uint8_t footprint[9]; /* +7 3x3 bytes, row-major: byte 3 * row + column (see ObjectFootprint) */
    uint8_t reserved[3];  /* +0x10 not read by the ported functions */
    uint8_t flags;        /* +0x13 bit 0 is tested by unported functions */
};

static_assert(sizeof(ObjectRecord) == 20, "a record is 20 bytes (stride 0x14)");
static_assert(offsetof(ObjectRecord, x) == 0, "x at +0");
static_assert(offsetof(ObjectRecord, y) == 2, "y at +2");
static_assert(offsetof(ObjectRecord, variant) == 4, "variant at +4");
static_assert(offsetof(ObjectRecord, kind) == 5, "kind at +5");
static_assert(offsetof(ObjectRecord, placed) == 6, "placed at +6");
static_assert(offsetof(ObjectRecord, footprint) == 7, "footprint at +7");
static_assert(offsetof(ObjectRecord, flags) == 0x13, "flags at +0x13");

} // namespace objects
} // namespace editor

#endif

/* EditingTwoByteRecord.hpp - the eight-byte record that the cursor preview draws with (guess: a record with two byte fields
 * at +4 and +5). It is made by S4R_CreateTwoByteRecord (0x428E50) as one of three kinds (EditingTwoByteRecordFirstKind,
 * EditingTwoByteRecordSecondKind, EditingTwoByteRecordThirdKind). The original's three vtables (0x448558, 0x448560 and
 * 0x448568) are one table read from three entries: each kind's slots are a tail of the first one. Here each kind is a class
 * with its own slots in the same order: slots 0 and 1 are the ones CursorPreview calls (the base's pure virtuals). */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"
#include "views/BlitRequest.hpp"

namespace editor {
namespace editing {

class EditingTwoByteRecord {
public:
    /* Slot 0: copies the picture (kind dependent conversion). Thiscall with the request by value; ret 0x38. */
    virtual void BlitPicture(views::BlitRequest request) = 0;

    /* Slot 1: copies the picture grey (kind dependent conversion). Thiscall with the request by value; ret 0x38. */
    virtual void BlitGreyPicture(views::BlitRequest request) = 0;

    /* the bytes of the constructors 0x428CB0, 0x428CD0 and 0x428CF0: first at +4, second at +5 (the second decides the
     * 555 or 565 conversion of the 4444 kinds) */
    uint8_t firstByte;
    uint8_t secondByte;

protected:
    EditingTwoByteRecord(uint8_t first, uint8_t second) : firstByte(first), secondByte(second) {}
};

static_assert(offsetof(EditingTwoByteRecord, firstByte) == 0x4, "EditingTwoByteRecord::firstByte");
static_assert(offsetof(EditingTwoByteRecord, secondByte) == 0x5, "EditingTwoByteRecord::secondByte");
static_assert(sizeof(EditingTwoByteRecord) == 0x8, "EditingTwoByteRecord is 8 bytes");

} // namespace editing
} // namespace editor

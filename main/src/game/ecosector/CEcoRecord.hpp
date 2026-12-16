/* game/ecosector/CEcoRecord.hpp - CEcoRecord: a 76-byte record (0x4C) with four dwords at +0x00, seven dwords at +0x10,
   a 16-byte block at +0x2C, a byte at +0x3C and a vector of 8-byte items at +0x40 (begin, end, storage end). It is the
   element of a vector that the slot 8 of CEcoManager pushes to (0x4FC7E0 is the insert). The owner and the meaning of
   the fields are not known yet; the name and the layout are provisional. Namespace game::ecosector. */
#ifndef S4R_CECORECORD_HPP
#define S4R_CECORECORD_HPP

#include "msvc6.h"

namespace game::ecosector {

struct CEcoRecord {
    static void CopyFrom(CEcoRecord *dst, const CEcoRecord *src);  /* 0x4FD4B0 (cdecl, 2 args, ret 0): copies src into dst; the inner items of dst are not freed first */
    void ClearItems();                                              /* 0x4F8510 (thiscall, ret 0): deletes the inner items and zeroes the vector pointers */

    uint32_t field00[4];                 /* +0x00: not known */
    uint32_t field10[7];                 /* +0x10: not known, copied as a block */
    uint32_t field2C[4];                 /* +0x2C: not known, copied as a block */
    uint8_t  field3C;                    /* +0x3C: not known */
    uint32_t *itemsBegin;                /* +0x40: begin of the inner items (8 bytes each); 0 when empty */
    uint32_t *itemsEnd;                  /* +0x44: one past the last item */
    uint32_t *itemsStorageEnd;           /* +0x48: end of the allocated storage */
};

static_assert(sizeof(CEcoRecord) == 0x4C, "CEcoRecord size");
static_assert(offsetof(CEcoRecord, field10) == 0x10, "CEcoRecord::field10");
static_assert(offsetof(CEcoRecord, field2C) == 0x2C, "CEcoRecord::field2C");
static_assert(offsetof(CEcoRecord, field3C) == 0x3C, "CEcoRecord::field3C");
static_assert(offsetof(CEcoRecord, itemsBegin) == 0x40, "CEcoRecord::itemsBegin");

} /* namespace game::ecosector */

void CC_CDECL S4R_CEcoRecord_CopyFrom(game::ecosector::CEcoRecord *dst, const game::ecosector::CEcoRecord *src);
void CC_THISCALL S4R_CEcoRecord_ClearItems(game::ecosector::CEcoRecord *self);

#endif

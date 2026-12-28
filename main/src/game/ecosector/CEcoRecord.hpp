/* game/ecosector/CEcoRecord.hpp - CEcoRecord: a 76-byte record (0x4C) with four dwords at +0x00, seven dwords at +0x10,
   a 16-byte block at +0x2C, a byte at +0x3C and a vector of 8-byte items at +0x40 (begin, end, storage end). It is the
   element of a vector that the slot 8 of CEcoManager pushes to (0x4FC7E0 is the insert). The owner and the meaning of
   the fields are not known yet; the name and the layout are provisional. Namespace game::ecosector. */
#ifndef S4R_CECORECORD_HPP
#define S4R_CECORECORD_HPP

#include "msvc6.h"
#include "game/ecosector/CEcoPairList.hpp"

namespace game::ecosector {

struct CEcoRecord {
    static void CopyFrom(CEcoRecord *dst, const CEcoRecord *src);  /* 0x4FD4B0 (cdecl, 2 args, ret 0): copies src into dst; the inner items of dst are not freed first */
    void ClearItems();                                              /* 0x4F8510 (thiscall, ret 0): deletes the inner items and zeroes the vector pointers */
    CEcoRecord &InitEmpty();                                        /* 0x4F84F0 (thiscall, no arguments, plain ret, returns this): the constructor the array iterator 0x5B03B6 gives CEcoRecord; field3C becomes the top byte of this (a quirk of the original, not a value passed in), and the three item pointers are zeroed */
    CEcoRecord &Assign(const CEcoRecord &src);                      /* 0x4FCB30 (thiscall, one argument, ret 4, returns this): operator=; copies the fields and the inner items, not field3C */
    static bool CopyReusingItems(const CEcoRecord *src, CEcoRecord *dst);  /* 0x4FBD40 (stdcall, two arguments, ret 8, returns bool): copies src into dst, reusing dst's item storage when it is big enough and reallocating otherwise; false when a pointer is null; field3C is not copied */
    CEcoRecord &CopyConstruct(const CEcoRecord &src);               /* 0x4F8540 (thiscall, one argument, ret 4, returns this): copy into a fresh record; copies every field including field3C, allocates new item storage and does not free anything first */

    /* +0x00: read as a CEcoManager::LevelQuery (x, y at +0 and +4, the level at +0xC, the dword at +8 unused): slot 66 writes the
       target level into [3] (the level word). The fields are copied together with the item storage. */
    uint32_t cellAndLevel[4];
    uint32_t field10[7];                 /* +0x10: not known, copied as a block */
    uint32_t field2C[4];                 /* +0x2C: not known, copied as a block */
    uint8_t  field3C;                    /* +0x3C: not known */
    CEcoPairList items;                  /* +0x40: the inner vector of 8-byte items */
};

static_assert(sizeof(CEcoRecord) == 0x4C, "CEcoRecord size");
static_assert(offsetof(CEcoRecord, field10) == 0x10, "CEcoRecord::field10");
static_assert(offsetof(CEcoRecord, field2C) == 0x2C, "CEcoRecord::field2C");
static_assert(offsetof(CEcoRecord, field3C) == 0x3C, "CEcoRecord::field3C");
static_assert(offsetof(CEcoRecord, items) == 0x40, "CEcoRecord::items");

} /* namespace game::ecosector */

void CC_CDECL S4R_CEcoRecord_CopyFrom(game::ecosector::CEcoRecord *dst, const game::ecosector::CEcoRecord *src);
void CC_THISCALL S4R_CEcoRecord_ClearItems(game::ecosector::CEcoRecord *self);
game::ecosector::CEcoRecord *CC_THISCALL S4R_CEcoRecord_Assign(game::ecosector::CEcoRecord *self, const game::ecosector::CEcoRecord *src);
bool CC_STDCALL S4R_CEcoRecord_CopyReusingItems(const game::ecosector::CEcoRecord *src, game::ecosector::CEcoRecord *dst);
game::ecosector::CEcoRecord *CC_THISCALL S4R_CEcoRecord_CopyConstruct(game::ecosector::CEcoRecord *self, const game::ecosector::CEcoRecord *src);
game::ecosector::CEcoRecord *CC_THISCALL S4R_CEcoRecord_InitEmpty(game::ecosector::CEcoRecord *self);

#endif

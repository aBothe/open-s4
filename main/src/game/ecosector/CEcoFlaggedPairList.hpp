/* game/ecosector/CEcoFlaggedPairList.hpp - CEcoFlaggedPairList: the 16-byte tail of CEcoRecord (0x4C): a flag byte at +0x00 and a
   CEcoPairList at +0x04 (begin, end, storage end). It is the block CEcoManager slot 6 builds on the stack and copies into the
   record at +0x3C. The meaning of the flag is not known; the name is provisional. Namespace game::ecosector. */
#ifndef S4R_CECOFLAGGEDPAIRLIST_HPP
#define S4R_CECOFLAGGEDPAIRLIST_HPP

#include "msvc6.h"
#include "game/ecosector/CEcoPairList.hpp"

namespace game::ecosector {

struct CEcoFlaggedPairList {
    /* 0x4FBF50 (thiscall, one argument, ret 4, returns this): copies the flag, then copies the items of src into a new block
       of (count * 8) bytes (count = 0 for an empty list, the allocation is 0 bytes then); this is a copy into an object that
       holds no items yet, so the old items are not freed. */
    CEcoFlaggedPairList *CopyFrom(const CEcoFlaggedPairList *src);
    /* 0x4FBFC0 (thiscall, ret 0): frees the items (the begin, even when null) and zeroes begin, end and storage end. The flag is
       not changed. */
    void ClearItems();
    /* 0x4FE0C0 (thiscall, no arguments; plain ret; returns this): zeroes all 16 bytes (the flag and the three item pointers). The
       original first stores a flag byte taken from the top byte of ecx, then overwrites all of it with zeros, so only zeros remain. */
    CEcoFlaggedPairList *InitZero();

    uint8_t flag;                    /* +0x00: not known */
    uint8_t unknown01[3];            /* +0x01..+0x03: padding in the original's copy (the copy moves only the flag byte) */
    CEcoPairList items;              /* +0x04: the inner vector of 8-byte items */
};

static_assert(sizeof(CEcoFlaggedPairList) == 0x10, "CEcoFlaggedPairList size");
static_assert(offsetof(CEcoFlaggedPairList, items) == 0x04, "CEcoFlaggedPairList::items");

} /* namespace game::ecosector */

/* 0x4FBFF0 (thiscall, one argument, ret 4, returns this): the vector's operator=. ecx and the argument point at the whole
   16-byte vector, so the items start at +4; the flag byte is not copied. */
game::ecosector::CEcoFlaggedPairList *CC_THISCALL S4R_CEcoFlaggedPairList_Assign(game::ecosector::CEcoFlaggedPairList *self, const game::ecosector::CEcoFlaggedPairList *src);
game::ecosector::CEcoFlaggedPairList *CC_THISCALL S4R_CEcoFlaggedPairList_CopyFrom(game::ecosector::CEcoFlaggedPairList *self, const game::ecosector::CEcoFlaggedPairList *src);
void CC_THISCALL S4R_CEcoFlaggedPairList_ClearItems(game::ecosector::CEcoFlaggedPairList *self);
game::ecosector::CEcoFlaggedPairList *CC_THISCALL S4R_CEcoFlaggedPairList_InitZero(game::ecosector::CEcoFlaggedPairList *self); /* 0x4FE0C0 (ret 0) */

#endif

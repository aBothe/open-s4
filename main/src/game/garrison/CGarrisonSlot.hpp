/* game/garrison/CGarrisonSlot.hpp - CGarrisonSlot (a guess, no RTTI: the 16-byte record of a garrison building's first list).
   The list is msvc6::Vector<CGarrisonSlot> in the building object (the owner of 0x462D50) at +0xB0: first at +0xB4, last at
   +0xB8, end at +0xBC.
   Fields as the insert 0x462FF0 copies them (it copies +0, the byte at +4, +8 and +0xC; the pad bytes +5..+7 are not copied,
   the rebuilt insert copies the whole struct, which differs only in those pads). The copy 0x4632A0 (CopyDown) copies all
   four dwords, so it is exact. */
#ifndef S4R_GARRISONSLOT_HPP
#define S4R_GARRISONSLOT_HPP

#include "msvc6.h"
#include "msvc6_vector.h"

namespace game::garrison {

struct CGarrisonSlot {
    /* +0x00: the meaning is not known. HasRemovableGarrisonSlot (CCart, 0x4620D0) reads it: the slot is removable when word0 is
       nonzero and isLocked is zero, so the name stays neutral. */
    uint32_t word0;
    uint8_t  isLocked;  /* +0x04: a byte (the insert copies it alone); set by LockGarrisonSlot, a locked slot is not removed */
    uint8_t  pad5[3];   /* +0x05 */
    uint32_t objectId;  /* +0x08: the object id of the settler or vehicle in the slot */
    uint32_t objectType; /* +0x0C: the object's type (the settler's type, or 0x2F / 1 for the refilled slots) */

    /* 0x463600 (cdecl, two arguments: the destination, the source; ret 0): the element copy of the slot list. Copies
       word0, isLocked, objectId and objectType (the pads are not copied, as the original); a null destination does nothing.
       Static: it does not use this. */
    static void CopyElement(CGarrisonSlot *dest, const CGarrisonSlot *src);
};

static_assert(sizeof(CGarrisonSlot) == 0x10, "a garrison slot is 0x10 bytes");
static_assert(offsetof(CGarrisonSlot, isLocked) == 0x04, "isLocked");
static_assert(offsetof(CGarrisonSlot, objectId) == 0x08, "objectId");

typedef msvc6::Vector<CGarrisonSlot> CGarrisonSlotList;

}

/* the hook entries: CopyDown for 0x4632A0 (thiscall: the list in ecx; dest and src as stack arguments; ret 8) and the
   insert for 0x462FF0 (thiscall: the list in ecx; the position, the count and the value as stack arguments; ret 0xC) */
game::garrison::CGarrisonSlot *CC_THISCALL S4R_CGarrisonSlotList_CopyDown(game::garrison::CGarrisonSlotList *self,
                                                                          game::garrison::CGarrisonSlot *dest,
                                                                          const game::garrison::CGarrisonSlot *src);
void CC_THISCALL S4R_CGarrisonSlotList_InsertN(game::garrison::CGarrisonSlotList *self, game::garrison::CGarrisonSlot *pos,
                                               unsigned count, const game::garrison::CGarrisonSlot *value);
/* 0x463600 (cdecl, ret 0): thunk to CGarrisonSlot::CopyElement */
void CC_CDECL S4R_CGarrisonSlot_CopyElement(game::garrison::CGarrisonSlot *dest, const game::garrison::CGarrisonSlot *src);

#endif

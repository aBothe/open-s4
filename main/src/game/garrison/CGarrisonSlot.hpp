/* game/garrison/CGarrisonSlot.hpp - CGarrisonSlot (a guess, no RTTI: the 16-byte record of a garrison building's first list):
   four dwords, copied as a whole. The list is msvc6::Vector<CGarrisonSlot>, in the building object (the owner of
   0x462D50) at +0xB0: first at +0xB4, last at +0xB8, end at +0xBC.
   The copy 0x4632A0 (CopyDown) is the list's clear when called with first and last. */
#ifndef S4R_GARRISONSLOT_HPP
#define S4R_GARRISONSLOT_HPP

#include "msvc6.h"
#include "msvc6_vector.h"

namespace game::garrison {

struct CGarrisonSlot {
    uint32_t word0;   /* +0x00 */
    uint32_t word1;   /* +0x04 */
    uint32_t word2;   /* +0x08 */
    uint32_t word3;   /* +0x0C */
};

static_assert(sizeof(CGarrisonSlot) == 0x10, "a garrison slot is 0x10 bytes");

typedef msvc6::Vector<CGarrisonSlot> CGarrisonSlotList;

}

/* the hook entry for 0x4632A0 (thiscall: the list in ecx; dest and src as stack arguments; ret 8) */
game::garrison::CGarrisonSlot *CC_THISCALL S4R_CGarrisonSlotList_CopyDown(game::garrison::CGarrisonSlotList *self,
                                                                          game::garrison::CGarrisonSlot *dest,
                                                                          const game::garrison::CGarrisonSlot *src);

#endif

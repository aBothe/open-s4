/**
 * @file CGarrisonSlot.cpp
 * @brief CGarrisonSlot (guess: the 16-byte record of a garrison building's first list)
 * @details
 *   `src/game/garrison/CGarrisonSlot.cpp` (with `CGarrisonSlot.hpp`)
 *   the list's copy `CGarrisonSlotList::CopyDown` (0x4632A0, msvc6::Vector::CopyDown): copies from src to last, sets last after them, returns dest; with dest = first and src = last the list is emptied. Called by 0x462D50 (the owner, not yet rebuilt) at the owner's +0xB0 list.
 *
 *   `src/game/garrison/CGarrisonSlot.cpp` (with `CGarrisonSlot.hpp`)
 *   the insert of the slot list `CGarrisonSlotList::InsertN` (0x462FF0): the msvc6 fill insert; the original's copy (0x463600) moves +0, the byte at +4, +8 and +0xC; the rebuilt copy is the whole struct (the pads +5..+7 differ). Checked: checkrets 0 mismatches (2115 hooks); romans1 seed trace identical with the inserts skipped and on (7 of 7).
 */

/* game/garrison/CGarrisonSlot.cpp - the hooks of the garrison slot list: CopyDown (0x4632A0) and the insert (0x462FF0);
   the bodies are msvc6::Vector::CopyDown and msvc6::Vector::InsertN. */
#include "msvc6.h"
#include "game/garrison/CGarrisonSlot.hpp"

game::garrison::CGarrisonSlot *CC_THISCALL S4R_CGarrisonSlotList_CopyDown(game::garrison::CGarrisonSlotList *self,
                                                                          game::garrison::CGarrisonSlot *dest,
                                                                          const game::garrison::CGarrisonSlot *src)
{
    return self->CopyDown(dest, src);
}

void CC_THISCALL S4R_CGarrisonSlotList_InsertN(game::garrison::CGarrisonSlotList *self, game::garrison::CGarrisonSlot *pos,
                                               unsigned count, const game::garrison::CGarrisonSlot *value)
{
    self->InsertN(pos, count, value);
}

/* 0x463600 (cdecl, two arguments; ret 0): the element copy of the slot list; the four fields the original moves */
void game::garrison::CGarrisonSlot::CopyElement(game::garrison::CGarrisonSlot *dest, const game::garrison::CGarrisonSlot *src)
{
    if (!dest)
        return;
    dest->word0 = src->word0;
    dest->isLocked = src->isLocked;
    dest->objectId = src->objectId;
    dest->objectType = src->objectType;
}

/* 0x463600: thunk to CGarrisonSlot::CopyElement (cdecl, ret 0) */
void CC_CDECL S4R_CGarrisonSlot_CopyElement(game::garrison::CGarrisonSlot *dest, const game::garrison::CGarrisonSlot *src)
{
    game::garrison::CGarrisonSlot::CopyElement(dest, src);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump to the static body) */
}

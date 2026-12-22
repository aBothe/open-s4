/* game/tasks/TaskEntryList.hpp - a small fixed list of 8 entries (4 bytes each: uint16 object id, then two bytes; the count is the byte at +0x20
   of the list). Three functions of the original work on it: 0x41BB60 (thiscall, one argument; ret 4): for each entry with a nonzero id,
   the object's virtual slot 20 is called with the argument; 0x41BBA0 (thiscall, no arguments; ret 0): for each entry with a nonzero id,
   slot 17 is called with (the entry's third byte, 0); then the list is cleared (0x41BBF0: the 32 bytes and the count set to 0).
   0x41A790 (thiscall, no arguments; ret 0; SEH-framed, the frame is not reproduced): the release of an owner's task lists: a type-9
   task (sub 0, value = the owner's id, pos 0, tail 0) goes to the list at +0x5C (slot 20 of each object) and the list is cleared; then,
   when the byte +0x47 is nonzero, it is set to 0 and slot 8 of the owner at +0x58 is called with the owner; then, when the byte +0x46
   is nonzero, it is set to 0 and slot 6 of the owner is called with the owner. Names are guesses from the use. */
#pragma once

#include "msvc6.h"

namespace game::tasks {

void VisitEntriesSlot20(void *list, uint32_t arg);
void VisitEntriesSlot17(void *list);
void ClearEntries(void *list);
void ReleaseTaskLists(void *self);

}

CC_THISCALL void S4R_VisitEntriesSlot20(void *self, uint32_t arg);
CC_THISCALL void S4R_VisitEntriesSlot17(void *self);
CC_THISCALL void S4R_ClearEntries(void *self);
CC_THISCALL void S4R_ReleaseTaskLists(void *self);

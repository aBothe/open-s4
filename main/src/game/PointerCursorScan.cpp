/* game/PointerCursorScan.cpp - 0x410A70, thiscall, ret 0.
 * Listing: push esi; mov esi,ecx; mov eax,[esi]; mov ecx,[esi+4]; cmp ecx,[eax+8]; jae end;
 * loop: mov edx,[esi+4]; push 1; mov ecx,[edx]; mov eax,[ecx]; call [eax+0xC] (predicate, thiscall, ret 4);
 * test al,al; jne end; mov eax,[esi+4]; mov ecx,[esi]; add eax,4; mov [esi+4],eax; mov edx,[ecx+8]; cmp eax,edx; jb loop;
 * end: pop esi; ret. The compares are unsigned. The end is read again on each step, as the listing does. */
#include "s4.h"
#include "game/PointerCursorScan.hpp"

namespace {

constexpr uintptr_t kRangeEndOffset = 0x08u;      /* dword in the control block: end of the range */
constexpr uintptr_t kPredicateSlotOffset = 0x0Cu; /* vtable slot 3 of the element */
constexpr uint32_t kSlotSize = 4u;

/* the dword at the end of the range, in the control block */
uint32_t &RangeEndWord(uintptr_t control) { return GAME_VAR(uint32_t, control + kRangeEndOffset); }

/* the vtable pointer of an element (its first dword) */
uint32_t &ObjectVtableWord(uint32_t element) { return GAME_VAR(uint32_t, element); }

/* the slot of the predicate in a vtable */
uint32_t &PredicateSlotWord(uintptr_t vtable) { return GAME_VAR(uint32_t, vtable + kPredicateSlotOffset); }

/* the element pointer stored at a cursor (a position in the range) */
uint32_t &ElementPointerAt(uint32_t cursor) { return GAME_VAR(uint32_t, cursor); }

uint32_t RangeEnd(const uint32_t *self)
{
    const uintptr_t control = static_cast<uintptr_t>(self[0]);
    return RangeEndWord(control);
}

bool PredicateHolds(uint32_t element)
{
    const uintptr_t vtable = static_cast<uintptr_t>(ObjectVtableWord(element));
    const uintptr_t slot = static_cast<uintptr_t>(PredicateSlotWord(vtable));
    const uint8_t answer = ((uint8_t(CC_THISCALL *)(void *, int32_t))slot)(reinterpret_cast<void *>(static_cast<uintptr_t>(element)), 1);
    return answer != 0;
}

} /* namespace */

void CC_THISCALL S4R_ScanUntilPredicate_410A70(uint32_t *self)
{
    if (self[1] >= RangeEnd(self)) {
        return;
    }
    for (;;) {
        const uint32_t cursor = self[1];
        if (PredicateHolds(ElementPointerAt(cursor))) {
            return;
        }
        self[1] = cursor + kSlotSize;
        if (!(self[1] < RangeEnd(self))) {
            return;
        }
    }
}

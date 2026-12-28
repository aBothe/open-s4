/* CEntityEventDequePopFront_Sweep14.cpp - 0x471FA0 (thiscall, one stack argument: the out record; ret 4).
 *
 * pop_front of a msvc6 deque of CEntityEvent (0x18-byte elements, blocks of 170) with the front element written to out:
 *   count == 0      out = { vtable 0x5C2524, 0, 0, 0, 0, 0 }; the deque is not touched.
 *   otherwise       the front element is read (its low type byte becomes out.event, its data1 and data2 are kept; the
 *                   element's data0 is read by the original but the copy writes 0 to out.data0 and out.type). The
 *                   element's first dword gets the vtable 0x5C2524 (the original does this). begin moves one element on. When
 *                   that leaves the block (or the deque empty), the first block is freed and begin moves to the next block;
 *                   the deque then empty clears begin and end and frees the map, otherwise begin is re-entered at the next
 *                   block (DequeIterator::Init, 0x472300).
 * The one unwind action of the original's frame (0x5B45B0 -> SetVtableOnly, 0x41A220) is a msvc6::UnwindGuard on a local
 * element. The copy is as the original writes it, bugs included. A member of msvc6::DequeRecord would be generic over the
 * element type, so this stays a free function for the CEntityEvent deque.
 */
#include "game/tasks/CEntityEventDequePopFront_Sweep14.hpp"
#include "msvc6.h"
#include "msvc6_deque.h"
#include "UnwindGuard.hpp"
#include "game/tasks/CEntityEvent.hpp"

namespace {

/* the vtable of CEntityEvent (0x5C2524) */
void *EntityEventVtable()
{
    return reinterpret_cast<void *>(static_cast<uintptr_t>(EXE_ADDRESS(0x005C2524)));
}

} // namespace

game::tasks::CEntityEvent *CC_THISCALL S4R_CEntityEventDequeRecord_PopFrontCopy(msvc6::DequeRecord<game::tasks::CEntityEvent> *self,
                                                         game::tasks::CEntityEvent *out)
{
    using game::tasks::CEntityEvent;
    using msvc6::DequeIterator;

    /* the original's frame local (ebp-0x24): its unwind action only sets the vtable */
    CEntityEvent unwindLocal = {};
    msvc6::UnwindGuard unwindGuard([&] { unwindLocal.SetVtableOnly(); });

    if (self->count == 0) {
        out->vtbl = EntityEventVtable();
        out->event = 0;
        out->type = 0;
        out->data0 = 0;
        out->data1 = 0;
        out->data2 = 0;
        unwindGuard.Dismiss();
        return out;
    }

    CEntityEvent *const element = self->begin.cur;
    const uint8_t typeByte = static_cast<uint8_t>(element->type);
    const int data1 = element->data1;
    const int data2 = element->data2;

    self->begin.cur = element + 1; /* one element of 0x18 bytes on */
    element->vtbl = EntityEventVtable();
    self->count -= 1;

    if (self->count == 0 || self->begin.cur == self->begin.blockEnd) {
        DequeIterator<CEntityEvent> *const begin = &self->begin;
        CEntityEvent **const firstBlockSlot = begin->node;
        begin->node = firstBlockSlot + 1;
        msvc6::DequeFree(*firstBlockSlot);
        if (self->count == 0) {
            begin->Clear();
            self->end.Clear();
            msvc6::DequeFree(self->map);
        } else {
            begin->Init(*begin->node, begin->node);
        }
    }

    out->vtbl = EntityEventVtable();
    out->event = typeByte;
    out->type = 0;
    out->data0 = 0;
    out->data1 = data1;
    out->data2 = data2;
    unwindGuard.Dismiss();
    return out;
}

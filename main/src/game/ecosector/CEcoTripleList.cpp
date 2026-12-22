/* game/ecosector/CEcoTripleList.cpp - CEcoTripleList::Insert (0x4FCD20), with its thunk.
   The original is the MSVC6 vector::insert(pos, count, value) over 12-byte elements, with the same algorithm as
   CEcoRecordList::Insert: the capacity path moves the tail up (or fills the raw slots and copies the tail), and the
   reallocation path copies begin..pos, the count values and pos..end into new storage of size + max(size, count) elements.
   The SEH frame is not used here (the original has none on this path).
   Open: the reallocation branch reads its bound from a stack slot that could not be reconciled by reading alone; the port uses the
   standard bound (the insert position). */
#include "game/ecosector/CEcoTripleList.hpp"

namespace game::ecosector {

namespace {

/* Number of elements from first to last (0 for a null first). */
uint32_t ElementsBetween(const CEcoTriple *first, const CEcoTriple *last)
{
    if (first == 0)
        return 0;
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(last) - reinterpret_cast<uintptr_t>(first)) / sizeof(CEcoTriple);
}

} /* namespace */

void CEcoTripleList::Insert(CEcoTriple *pos, uint32_t count, const CEcoTriple *value)
{
    if (count == 0)
        return;

    const uint32_t spare = ElementsBetween(end, storageEnd);
    if (spare >= count) {
        CEcoTriple *oldEnd = end;
        const uint32_t after = ElementsBetween(pos, oldEnd);

        if (after >= count) {
            /* the last count elements go into the raw slots after the end, the rest moves up from the top down, then the
               count slots at pos take the value */
            CEcoTriple *out = oldEnd;
            for (CEcoTriple *from = oldEnd - count; from != oldEnd; ++from, ++out)
                *out = *from;
            end = oldEnd + count;
            CEcoTriple *dst = oldEnd;
            CEcoTriple *src = oldEnd - count;
            while (src != pos) {
                --dst;
                --src;
                *dst = *src;
            }
            for (CEcoTriple *p = pos; p != pos + count; ++p)
                *p = *value;
            return;
        }

        /* count is larger than the elements after pos: fill count - after raw slots with value, copy the tail after them,
           then assign value over the old tail */
        const uint32_t extra = count - after;
        CEcoTriple *out = oldEnd;
        for (uint32_t i = 0; i < extra; ++i, ++out)
            *out = *value;
        for (CEcoTriple *from = pos; from != oldEnd; ++from, ++out)
            *out = *from;
        end = out;
        for (CEcoTriple *p = pos; p != oldEnd; ++p)
            *p = *value;
        return;
    }

    /* not enough capacity: new storage of size + max(size, count) elements; the old elements are copied up to pos, then the
       count values, then pos..end */
    const uint32_t size = ElementsBetween(begin, end);
    const uint32_t newSize = size + (size > count ? size : count);
    CEcoTriple *storage = reinterpret_cast<CEcoTriple *>(((void *(CC_CDECL *)(uint32_t))0x005B0242)(newSize * sizeof(CEcoTriple)));

    CEcoTriple *out = storage;
    for (CEcoTriple *from = begin; from != pos; ++from, ++out)
        *out = *from;
    for (uint32_t i = 0; i < count; ++i, ++out)
        *out = *value;
    for (CEcoTriple *from = pos; from != end; ++from, ++out)
        *out = *from;

    ((void (CC_CDECL *)(void *))0x005AFEF6)(begin);

    begin = storage;
    end = out;
    storageEnd = storage + newSize;
}

} /* namespace game::ecosector */

void CC_THISCALL S4R_CEcoTripleList_Insert(game::ecosector::CEcoTripleList *self, game::ecosector::CEcoTriple *pos, uint32_t count, const game::ecosector::CEcoTriple *value)
{
    self->Insert(pos, count, value);
    /* the last call is not a tail jump, so the thunk keeps its own return (see the checkrets note in SKILL.md) */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x4FD060 is byte-identical to 0x4FCD20 (the same vector insert, the same 209 instructions; CEcoManager slot 63 calls it with
   CEcoTriple elements), so its thunk is the same rebuilt Insert. Thiscall, three stack arguments; ret 0xC. */
void CC_THISCALL S4R_CEcoTripleList_Insert4FD060(game::ecosector::CEcoTripleList *self, game::ecosector::CEcoTriple *pos, uint32_t count, const game::ecosector::CEcoTriple *value)
{
    self->Insert(pos, count, value);
    __asm__ __volatile__("" ::: "memory");
}

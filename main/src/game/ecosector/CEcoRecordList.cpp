/* game/ecosector/CEcoRecordList.cpp - CEcoRecordList (new, provisional name): the vector of 76-byte records pushed to by
   CEcoManager slot 8. Insert (0x4FC7E0, thiscall; vector::insert of a count of one value) is rebuilt with its thunk.
   CEcoRecord::Assign (0x4FCB30, operator=) is added.
   The original is the MSVC6 vector::insert(pos, count, value) over 76-byte records. The SEH frame is not used here.
   Raw slots (past end, or new storage) are filled with CEcoRecord::CopyFrom, live records with CEcoRecord::Assign,
   and the old records are cleared with ClearItems before their storage is freed. */
#include "game/ecosector/CEcoRecordList.hpp"

namespace game::ecosector {

namespace {

/* Number of records from first to last (0 for a null first). */
uint32_t RecordsBetween(const CEcoRecord *first, const CEcoRecord *last)
{
    if (first == 0)
        return 0;
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(last) - reinterpret_cast<uintptr_t>(first)) / sizeof(CEcoRecord);
}

} /* namespace */

void CEcoRecordList::Insert(CEcoRecord *pos, uint32_t count, const CEcoRecord *value)
{
    if (count == 0)
        return;

    const uint32_t spare = RecordsBetween(end, storageEnd);
    if (spare >= count) {
        CEcoRecord *oldEnd = end;
        const uint32_t after = RecordsBetween(pos, oldEnd);

        if (after >= count) {
            /* copy the last count records into the raw slots after the end, then move the rest up from the top down */
            CEcoRecord *out = oldEnd;
            for (CEcoRecord *from = oldEnd - count; from != oldEnd; ++from, ++out)
                CEcoRecord::CopyFrom(out, from);
            end = oldEnd + count;
            CEcoRecord *dst = oldEnd;
            CEcoRecord *src = oldEnd - count;
            while (src != pos) {
                --dst;
                --src;
                dst->Assign(*src);
            }
            for (CEcoRecord *p = pos; p != pos + count; ++p)
                p->Assign(*value);
            return;
        }

        /* count is larger than the records after pos: fill count - after raw slots with value, copy the tail after them,
           then assign value over the old tail */
        const uint32_t extra = count - after;
        CEcoRecord *out = oldEnd;
        for (uint32_t i = 0; i < extra; ++i, ++out)
            CEcoRecord::CopyFrom(out, value);
        for (CEcoRecord *from = pos; from != oldEnd; ++from, ++out)
            CEcoRecord::CopyFrom(out, from);
        end = out;
        for (CEcoRecord *p = pos; p != oldEnd; ++p)
            p->Assign(*value);
        return;
    }

    /* not enough capacity: new storage of size + max(size, count) records */
    const uint32_t size = RecordsBetween(begin, end);
    const uint32_t newSize = size + (size > count ? size : count);
    CEcoRecord *storage = reinterpret_cast<CEcoRecord *>(((void *(CC_CDECL *)(uint32_t))0x005B0242)(newSize * sizeof(CEcoRecord)));

    CEcoRecord *out = storage;
    for (CEcoRecord *from = begin; from != pos; ++from, ++out)
        CEcoRecord::CopyFrom(out, from);
    for (uint32_t i = 0; i < count; ++i, ++out)
        CEcoRecord::CopyFrom(out, value);
    for (CEcoRecord *from = pos; from != end; ++from, ++out)
        CEcoRecord::CopyFrom(out, from);

    for (CEcoRecord *from = begin; from != end; ++from)
        from->ClearItems();
    ((void (CC_CDECL *)(void *))0x005AFEF6)(begin);

    begin = storage;
    end = out;
    storageEnd = storage + newSize;
}

} /* namespace game::ecosector */

void CC_THISCALL S4R_CEcoRecordList_Insert(game::ecosector::CEcoRecordList *self, game::ecosector::CEcoRecord *pos, uint32_t count, const game::ecosector::CEcoRecord *value)
{
    self->Insert(pos, count, value);
    /* the last call is not a tail jump, so the thunk keeps its own return (see the checkrets note in SKILL.md) */
    __asm__ __volatile__("" ::: "memory");
}

/* game/ecosector/CEcoListItemList.cpp - CEcoListItemList (new, provisional name): the vector of 36-byte CEcoListItem
   elements. Insert (0x4FC4A0, thiscall, ret 0xC; vector::insert of a count of one value) is rebuilt with its thunk.
   The element assign (the key, then the vector assigns 0x4FD590 and 0x4FD720) and the element release (the body of 0x4F7AF0)
   are members; the two vector assigns are still original and called by address.
   The original is the MSVC6 vector::insert(pos, count, value) over 36-byte elements. The SEH frame is not used here.
   Raw slots (past the end, or new storage) are filled with CEcoListItem::CopyConstruct, live elements with
   CEcoListItem::Assign, and the old elements are released with ReleaseVectors before their storage is freed. */
#include "game/ecosector/CEcoListItemList.hpp"

namespace game::ecosector {

namespace {

/* Number of elements from first to last (0 for a null first). */
uint32_t ElementsBetween(const CEcoListItem *first, const CEcoListItem *last)
{
    if (first == 0)
        return 0;
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(last) - reinterpret_cast<uintptr_t>(first)) / sizeof(CEcoListItem);
}

} /* namespace */

void CEcoListItemList::Insert(CEcoListItem *pos, uint32_t count, const CEcoListItem *value)
{
    if (count == 0)
        return;

    const uint32_t spare = ElementsBetween(end, storageEnd);
    if (spare >= count) {
        CEcoListItem *oldEnd = end;
        const uint32_t after = ElementsBetween(pos, oldEnd);

        if (after >= count) {
            /* copy the last count elements into the raw slots after the end, then move the rest up from the top down */
            CEcoListItem *out = oldEnd;
            for (CEcoListItem *from = oldEnd - count; from != oldEnd; ++from, ++out)
                CEcoListItem::CopyConstruct(out, from);
            end = oldEnd + count;
            CEcoListItem *dst = oldEnd;
            CEcoListItem *src = oldEnd - count;
            while (src != pos) {
                --dst;
                --src;
                dst->Assign(*src);
            }
            for (CEcoListItem *p = pos; p != pos + count; ++p)
                p->Assign(*value);
            return;
        }

        /* count is larger than the elements after pos: fill count - after raw slots with value, copy the tail after them,
           then assign value over the old tail */
        const uint32_t extra = count - after;
        CEcoListItem *out = oldEnd;
        for (uint32_t i = 0; i < extra; ++i, ++out)
            CEcoListItem::CopyConstruct(out, value);
        for (CEcoListItem *from = pos; from != oldEnd; ++from, ++out)
            CEcoListItem::CopyConstruct(out, from);
        end = out;
        for (CEcoListItem *p = pos; p != oldEnd; ++p)
            p->Assign(*value);
        return;
    }

    /* not enough capacity: new storage of size + max(size, count) elements */
    const uint32_t size = ElementsBetween(begin, end);
    const uint32_t newSize = size + (size > count ? size : count);
    CEcoListItem *storage = reinterpret_cast<CEcoListItem *>(((void *(CC_CDECL *)(uint32_t))0x005B0242)(newSize * sizeof(CEcoListItem)));

    CEcoListItem *out = storage;
    for (CEcoListItem *from = begin; from != pos; ++from, ++out)
        CEcoListItem::CopyConstruct(out, from);
    for (uint32_t i = 0; i < count; ++i, ++out)
        CEcoListItem::CopyConstruct(out, value);
    for (CEcoListItem *from = pos; from != end; ++from, ++out)
        CEcoListItem::CopyConstruct(out, from);

    for (CEcoListItem *from = begin; from != end; ++from)
        from->ReleaseVectors();
    ((void (CC_CDECL *)(void *))0x005AFEF6)(begin);

    begin = storage;
    end = out;
    storageEnd = storage + newSize;
}

/* 0x4FC1B0 (thiscall, no arguments; ret 0): each element from begin up to end (stride 0x24) is released with ReleaseVectors
   (0x4F7AF0), then the storage at begin is freed with the cdecl delete (0x5AFEF6), even when it is null, and begin, end and
   storageEnd are zeroed. The function has no SEH frame. It is the element destructor of the entry headers of CEcoManager. */
void CEcoListItemList::ReleaseStorage()
{
    constexpr uintptr_t kItemSize = 0x24;
    const uintptr_t last = reinterpret_cast<uintptr_t>(end);
    for (uintptr_t item = reinterpret_cast<uintptr_t>(begin); item != last; item += kItemSize)
        reinterpret_cast<CEcoListItem *>(item)->ReleaseVectors();
    reinterpret_cast<void (CC_CDECL *)(void *)>(0x005AFEF6)(begin);
    begin = nullptr;
    end = nullptr;
    storageEnd = nullptr;
}

} /* namespace game::ecosector */

void CC_THISCALL S4R_CEcoListItemList_Insert(game::ecosector::CEcoListItemList *self, game::ecosector::CEcoListItem *pos, uint32_t count, const game::ecosector::CEcoListItem *value)
{
    self->Insert(pos, count, value);
    /* the last call is not a tail jump, so the thunk keeps its own thiscall return (see the checkrets note in SKILL.md) */
    __asm__ __volatile__("" ::: "memory");
}

void CC_THISCALL S4R_CEcoListItemList_ReleaseStorage(game::ecosector::CEcoListItemList *self)
{
    self->ReleaseStorage();
    S4R_NO_TAIL_JUMP();
}

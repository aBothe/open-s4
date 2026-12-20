/* game/ecosector/CEcoListItem.cpp - CEcoListItem (new, provisional name): the 36-byte element (0x24) of a vector with a
   word key, a flag, a dword vector and a byte vector. CopyConstruct (0x4FD3C0, cdecl, copies into raw storage, allocating
   both vectors) is rebuilt as a static member with its thunk. It is called by the rebuilt CEcoListItemList::Insert (0x4FC4A0). */
#include "game/ecosector/CEcoListItem.hpp"

namespace game::ecosector {

/* 0x4FD3C0 (cdecl): the dword vector gets storage for (end - begin) / 4 dwords (0 when the source is empty) and the source
   dwords are copied into it; the byte vector gets storage for end - begin bytes and the bytes are copied the same way.
   The original tests each allocation before storing into it, and the port keeps those tests. */
void CEcoListItem::CopyConstruct(CEcoListItem *dst, const CEcoListItem *src)
{
    if (dst == 0)
        return;

    dst->key = src->key;
    dst->flag = src->flag;

    /* dword vector: count = (end - begin) >> 2, clamped to zero, and zero when the source begin is null */
    int32_t count = 0;
    if (src->ids != 0)
        count = static_cast<int32_t>(reinterpret_cast<uintptr_t>(src->idsEnd) - reinterpret_cast<uintptr_t>(src->ids)) >> 2;   /* sar eax, 2 */
    if (count < 0)
        count = 0;
    uint32_t *out = reinterpret_cast<uint32_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242)(static_cast<uint32_t>(count) * 4));
    dst->ids = out;

    const uint32_t *from = src->ids;
    const uint32_t *to = src->idsEnd;
    if (from != to) {
        for (; from != to; ++from, ++out) {
            if (out != 0)
                *out = *from;
        }
    }
    dst->idsEnd = out;
    dst->idsStorageEnd = out;

    dst->tag = src->tag;

    /* byte vector: size = end - begin, clamped to zero, and zero when the source begin is null */
    int32_t byteCount = 0;
    if (src->bytes != 0)
        byteCount = static_cast<int32_t>(src->bytesEnd - src->bytes);
    if (byteCount < 0)
        byteCount = 0;
    uint8_t *bout = reinterpret_cast<uint8_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242)(static_cast<uint32_t>(byteCount)));
    dst->bytes = bout;

    const uint8_t *bfrom = src->bytes;
    const uint8_t *bto = src->bytesEnd;
    if (bfrom != bto) {
        for (; bfrom != bto; ++bfrom, ++bout) {
            if (bout != 0)
                *bout = *bfrom;
        }
    }
    dst->bytesEnd = bout;
    dst->bytesStorageEnd = bout;
}

/* The two vector assignments take the vector header as this (the header's begin is 4 bytes in) and the source header as one
   stack argument; both are still original, so they are called by address with the same convention. */
CEcoListItem &CEcoListItem::Assign(const CEcoListItem &src)
{
    key = src.key;
    ((void (CC_THISCALL *)(void *, const void *))0x004FD590)(reinterpret_cast<uint8_t *>(this) + 4, reinterpret_cast<const uint8_t *>(&src) + 4);
    ((void (CC_THISCALL *)(void *, const void *))0x004FD720)(reinterpret_cast<uint8_t *>(this) + 0x14, reinterpret_cast<const uint8_t *>(&src) + 0x14);
    return *this;
}

/* 0x4F7AF0: the byte vector is freed first, then the dword vector; both headers are zeroed. */
void CEcoListItem::ReleaseVectors()
{
    ((void (CC_CDECL *)(void *))0x005AFEF6)(bytes);
    bytes = 0;
    bytesEnd = 0;
    bytesStorageEnd = 0;
    ((void (CC_CDECL *)(void *))0x005AFEF6)(ids);
    ids = 0;
    idsEnd = 0;
    idsStorageEnd = 0;
}

} /* namespace game::ecosector */

void CC_CDECL S4R_CEcoListItem_CopyConstruct(game::ecosector::CEcoListItem *dst, const game::ecosector::CEcoListItem *src)
{
    game::ecosector::CEcoListItem::CopyConstruct(dst, src);
    /* the last call is not a tail jump, so the thunk keeps its own cdecl return (see the checkrets note in SKILL.md) */
    __asm__ __volatile__("" ::: "memory");
}

void CC_THISCALL S4R_CEcoListItem_ReleaseVectors(game::ecosector::CEcoListItem *self)
{
    self->ReleaseVectors();
    /* the last call is not a tail jump, so the thunk keeps its own ret (see the checkrets note in SKILL.md) */
    __asm__ __volatile__("" ::: "memory");
}

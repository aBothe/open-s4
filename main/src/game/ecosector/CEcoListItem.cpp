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

namespace {

/* The MSVC6 vector assign, instantiated in the original as 0x4FD590 (dword elements) and 0x4FD720 (byte elements), both
   thiscall with the source vector header, ret 4. The header's allocator byte is not copied. Three branches, with unsigned
   size tests: the source fits the elements in use; it fits the storage (assign the elements in use, construct the rest at the
   old end); else free and allocate. Element writes past the old end are skipped on a null pointer, as in the original. */
template <typename T>
void AssignVector(T *&begin, T *&end, T *&storageEnd, const T *srcBegin, const T *srcEnd)
{
    const size_t count = srcBegin != nullptr ? static_cast<size_t>(srcEnd - srcBegin) : 0;
    const size_t used = begin != nullptr ? static_cast<size_t>(end - begin) : 0;

    if (count <= used) {
        T *out = begin;
        for (const T *p = srcBegin; p != srcEnd; ++p, ++out)
            *out = *p;
        end = begin + count;
        return;
    }

    if (begin != nullptr && count <= static_cast<size_t>(storageEnd - begin)) {
        const T *limit = srcBegin + used;
        T *out = begin;
        for (const T *p = srcBegin; p != limit; ++p, ++out)
            *out = *p;
        T *tail = end;
        for (const T *p = limit; p != srcEnd; ++p, ++tail) {
            if (tail != nullptr)
                *tail = *p;
        }
        end = begin + count;
        return;
    }

    ((void (CC_CDECL *)(void *))0x005AFEF6)(begin);              /* operator delete */
    T *out = static_cast<T *>(((void *(CC_CDECL *)(uint32_t))0x005B0242)(static_cast<uint32_t>(count * sizeof(T))));  /* operator new */
    begin = out;
    for (const T *p = srcBegin; p != srcEnd; ++p, ++out) {
        if (out != nullptr)
            *out = *p;
    }
    end = out;
    storageEnd = out;
}

} /* namespace */

void CEcoListItem::AssignIds(const CEcoListItem &src)
{
    if (this != &src)
        AssignVector(ids, idsEnd, idsStorageEnd, src.ids, src.idsEnd);
}

void CEcoListItem::AssignBytes(const CEcoListItem &src)
{
    if (this != &src)
        AssignVector(bytes, bytesEnd, bytesStorageEnd, src.bytes, src.bytesEnd);
}

/* The key is copied; the two vectors are assigned by AssignIds (0x4FD590) and AssignBytes (0x4FD720). */
CEcoListItem &CEcoListItem::Assign(const CEcoListItem &src)
{
    key = src.key;
    AssignIds(src);
    AssignBytes(src);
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

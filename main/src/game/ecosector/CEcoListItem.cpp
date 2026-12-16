/* game/ecosector/CEcoListItem.cpp - CEcoListItem::CopyConstruct (0x4FD3C0) with its thunk. */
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

} /* namespace game::ecosector */

void CC_CDECL S4R_CEcoListItem_CopyConstruct(game::ecosector::CEcoListItem *dst, const game::ecosector::CEcoListItem *src)
{
    game::ecosector::CEcoListItem::CopyConstruct(dst, src);
    /* the last call is not a tail jump, so the thunk keeps its own cdecl return (see the checkrets note in SKILL.md) */
    __asm__ __volatile__("" ::: "memory");
}

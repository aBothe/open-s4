/* game/ecosector/CEcoRecord.cpp - CEcoRecord::CopyFrom (0x4FD4B0) and CEcoRecord::ClearItems (0x4F8510), with their thunks. */
#include "game/ecosector/CEcoRecord.hpp"

namespace game::ecosector {

/* 0x4FD4B0 (cdecl): the original is an operator= with an SEH frame, which is dropped here. Copies the fixed fields, then
   allocates new storage for the items (the size is the byte size of the source items, 0 when empty) and copies them. */
void CEcoRecord::CopyFrom(CEcoRecord *dst, const CEcoRecord *src)
{
    for (int i = 0; i < 4; ++i)
        dst->field00[i] = src->field00[i];
    for (int i = 0; i < 7; ++i)
        dst->field10[i] = src->field10[i];
    for (int i = 0; i < 4; ++i)
        dst->field2C[i] = src->field2C[i];
    dst->field3C = src->field3C;

    uint32_t bytes = 0;
    if (src->items.begin != 0) {
        const int32_t span = static_cast<int32_t>(reinterpret_cast<uintptr_t>(src->items.end) - reinterpret_cast<uintptr_t>(src->items.begin));
        const int32_t count = span >> 3;                 /* sar eax, 3 */
        bytes = count < 0 ? 0 : static_cast<uint32_t>(count) << 3;   /* jge clamp, then shl eax, 3 */
    }
    uint32_t *storage = reinterpret_cast<uint32_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242)(bytes));
    dst->items.begin = storage;

    const uint32_t *from = src->items.begin;
    const uint32_t *to = src->items.end;
    uint32_t *out = storage;
    if (from != to && out != 0) {
        for (; from != to; from += 2, out += 2) {
            out[0] = from[0];
            out[1] = from[1];
        }
    }
    dst->items.end = out;
    dst->items.storageEnd = out;
}

/* 0x4FCB30 (thiscall, one argument): the original is operator=. The fixed fields are copied (not field3C), then the inner
   items are assigned as CEcoPairList::Assign does. A self-assignment returns at once. */
CEcoRecord &CEcoRecord::Assign(const CEcoRecord &src)
{
    if (this == &src)
        return *this;
    for (int i = 0; i < 4; ++i)
        field00[i] = src.field00[i];
    for (int i = 0; i < 7; ++i)
        field10[i] = src.field10[i];
    for (int i = 0; i < 4; ++i)
        field2C[i] = src.field2C[i];
    items.Assign(src.items);
    return *this;
}

/* 0x4F8510 (thiscall, no args): deletes the inner items (even when null) and zeroes the three vector pointers. */
void CEcoRecord::ClearItems()
{
    ((void (CC_CDECL *)(void *))0x005AFEF6)(items.begin);
    items.begin = 0;
    items.end = 0;
    items.storageEnd = 0;
}

/* 0x4FBD40 (stdcall, two arguments, ret 8): the fixed fields are copied (field3C is not). The item storage of dst is reused
   when the source count fits its capacity; otherwise the storage is freed and allocated again. The original calls the empty
   stub 0x4FC1F0 before the free; that stub is a bare ret 8, so it is omitted. Returns false when either pointer is null. */
bool CEcoRecord::CopyReusingItems(const CEcoRecord *src, CEcoRecord *dst)
{
    if (src == 0 || dst == 0)
        return false;
    for (int i = 0; i < 4; ++i)
        dst->field00[i] = src->field00[i];
    for (int i = 0; i < 7; ++i)
        dst->field10[i] = src->field10[i];
    for (int i = 0; i < 4; ++i)
        dst->field2C[i] = src->field2C[i];

    /* item counts are (end - begin) >> 3, and 0 when begin is null */
    const int32_t srcCount = src->items.begin != 0
        ? static_cast<int32_t>(reinterpret_cast<uintptr_t>(src->items.end) - reinterpret_cast<uintptr_t>(src->items.begin)) >> 3
        : 0;
    const int32_t capacity = dst->items.begin != 0
        ? static_cast<int32_t>(reinterpret_cast<uintptr_t>(dst->items.storageEnd) - reinterpret_cast<uintptr_t>(dst->items.begin)) >> 3
        : 0;

    uint32_t *out = dst->items.begin;
    if (srcCount > capacity) {
        ((void (CC_CDECL *)(void *))0x005AFEF6)(dst->items.begin);
        int32_t count = srcCount < 0 ? 0 : srcCount;
        out = reinterpret_cast<uint32_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242)(static_cast<uint32_t>(count) << 3));
        dst->items.begin = out;
    }
    for (const uint32_t *p = src->items.begin; p != src->items.end; p += 2, out += 2) {
        out[0] = p[0];
        out[1] = p[1];
    }
    dst->items.end = out;
    if (srcCount > capacity)
        dst->items.storageEnd = out;
    return true;
}

} /* namespace game::ecosector */

game::ecosector::CEcoRecord *CC_THISCALL S4R_CEcoRecord_Assign(game::ecosector::CEcoRecord *self, const game::ecosector::CEcoRecord *src)
{
    return &self->Assign(*src);
}

void CC_CDECL S4R_CEcoRecord_CopyFrom(game::ecosector::CEcoRecord *dst, const game::ecosector::CEcoRecord *src)
{
    game::ecosector::CEcoRecord::CopyFrom(dst, src);
    /* the last call is not a tail jump, so the thunk keeps its own cdecl return (see the checkrets note in SKILL.md) */
    __asm__ __volatile__("" ::: "memory");
}

bool CC_STDCALL S4R_CEcoRecord_CopyReusingItems(const game::ecosector::CEcoRecord *src, game::ecosector::CEcoRecord *dst)
{
    return game::ecosector::CEcoRecord::CopyReusingItems(src, dst);
}

void CC_THISCALL S4R_CEcoRecord_ClearItems(game::ecosector::CEcoRecord *self)
{
    self->ClearItems();
    __asm__ __volatile__("" ::: "memory");
}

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
    if (src->itemsBegin != 0) {
        const int32_t span = static_cast<int32_t>(reinterpret_cast<uintptr_t>(src->itemsEnd) - reinterpret_cast<uintptr_t>(src->itemsBegin));
        const int32_t items = span >> 3;                 /* sar eax, 3 */
        bytes = items < 0 ? 0 : static_cast<uint32_t>(items) << 3;   /* jge clamp, then shl eax, 3 */
    }
    uint32_t *storage = reinterpret_cast<uint32_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242)(bytes));
    dst->itemsBegin = storage;

    const uint32_t *from = src->itemsBegin;
    const uint32_t *to = src->itemsEnd;
    uint32_t *out = storage;
    if (from != to && out != 0) {
        for (; from != to; from += 2, out += 2) {
            out[0] = from[0];
            out[1] = from[1];
        }
    }
    dst->itemsEnd = out;
    dst->itemsStorageEnd = out;
}

/* 0x4F8510 (thiscall, no args): deletes the inner items (even when null) and zeroes the three vector pointers. */
void CEcoRecord::ClearItems()
{
    ((void (CC_CDECL *)(void *))0x005AFEF6)(itemsBegin);
    itemsBegin = 0;
    itemsEnd = 0;
    itemsStorageEnd = 0;
}

} /* namespace game::ecosector */

void CC_CDECL S4R_CEcoRecord_CopyFrom(game::ecosector::CEcoRecord *dst, const game::ecosector::CEcoRecord *src)
{
    game::ecosector::CEcoRecord::CopyFrom(dst, src);
    /* the last call is not a tail jump, so the thunk keeps its own cdecl return (see the checkrets note in SKILL.md) */
    __asm__ __volatile__("" ::: "memory");
}

void CC_THISCALL S4R_CEcoRecord_ClearItems(game::ecosector::CEcoRecord *self)
{
    self->ClearItems();
    __asm__ __volatile__("" ::: "memory");
}

/* game/ecosector/CEcoRecord.cpp - CEcoRecord (provisional name): the 76-byte record of CEcoRecordList, with its thunks.
   CopyFrom (0x4FD4B0, cdecl) copies the fixed fields and the 8-byte items; the SEH frame of the original is dropped.
   ClearItems (0x4F8510) deletes the items and zeroes the pointers.
   CopyReusingItems (0x4FBD40, stdcall, returns bool) copies a record into another one, reusing the destination's item storage when it
   fits and reallocating otherwise; false when a pointer is null.
   CopyConstruct (0x4F8540, thiscall, one argument, returns this) is the copy into a fresh record used by CEcoManager slot 6; it copies
   every field including field3C and allocates the items, and its item loop advances the end pointers even when the storage is null.
   InitEmpty (0x4F84F0, thiscall, no arguments) is the constructor that slot 6 gives the record iterator 0x5B03B6: it sets field3C to the
   top byte of this (the original's stack-temp quirk) and zeroes the item pointers.
   Assign (0x4FCB30, operator=) is the element assign of CEcoRecordList::Insert. */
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

/* 0x4F84F0 (thiscall, no arguments, plain ret, returns this): the original pushes ecx and then reads the byte at esp+3, which
   is the top byte of that pushed this, so field3C is this >> 24 (the quirk is kept). The three item pointers are zeroed; the
   pushed slot is not needed, and the rebuilt body computes the same byte from this. */
CEcoRecord &CEcoRecord::InitEmpty()
{
    field3C = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
    items.begin = 0;
    items.end = 0;
    items.storageEnd = 0;
    return *this;
}

/* 0x4FBD40 (stdcall, two arguments, ret 8): copies the fixed fields (field3C is not copied) and then assigns the items with
   CEcoPairList::Assign, which is the same three-case copy the original runs on the tail. Returns false when either pointer is
   null. The original's empty stub 0x4FC1F0 (a bare ret 8) is not called. */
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
    dst->items.Assign(src->items);
    return true;
}

/* 0x4F8540 (thiscall, one argument, ret 4, returns this): the copy into a fresh record, used by slot 6 of CEcoManager. Copies
   every field including field3C, then allocates the items as CopyFrom does. The item loop differs from CopyFrom in one way
   that is kept on purpose: the source is walked item by item, each copied only when the storage is not null, and the end
   pointers advance for every source item even when the storage is null (CopyFrom leaves the end at null then). */
CEcoRecord &CEcoRecord::CopyConstruct(const CEcoRecord &src)
{
    for (int i = 0; i < 4; ++i)
        field00[i] = src.field00[i];
    for (int i = 0; i < 7; ++i)
        field10[i] = src.field10[i];
    for (int i = 0; i < 4; ++i)
        field2C[i] = src.field2C[i];
    field3C = src.field3C;

    uint32_t bytes = 0;
    if (src.items.begin != 0) {
        const int32_t span = static_cast<int32_t>(reinterpret_cast<uintptr_t>(src.items.end) - reinterpret_cast<uintptr_t>(src.items.begin));
        const int32_t count = span >> 3;
        bytes = count < 0 ? 0 : static_cast<uint32_t>(count) << 3;
    }
    uint32_t *storage = reinterpret_cast<uint32_t *>(((void *(CC_CDECL *)(uint32_t))0x005B0242)(bytes));
    items.begin = storage;

    const uint32_t *from = src.items.begin;
    const uint32_t *to = src.items.end;
    uint32_t *out = storage;
    for (; from != to; from += 2, out += 2) {
        if (out != 0) {
            out[0] = from[0];
            out[1] = from[1];
        }
    }
    items.end = out;
    items.storageEnd = out;
    return *this;
}

} /* namespace game::ecosector */

game::ecosector::CEcoRecord *CC_THISCALL S4R_CEcoRecord_CopyConstruct(game::ecosector::CEcoRecord *self, const game::ecosector::CEcoRecord *src)
{
    return &self->CopyConstruct(*src);
}

game::ecosector::CEcoRecord *CC_THISCALL S4R_CEcoRecord_InitEmpty(game::ecosector::CEcoRecord *self)
{
    return &self->InitEmpty();
}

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

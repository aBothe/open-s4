/**
 * @file CAIEventQueue.cpp
 * @brief CAIEventQueue (namespace game::ai): vtable 0x5F6470, no base; Load, Save and Front rebuilt.
 * @details
 *   Complete: the vtable has three code slots, all rebuilt.
 *   Front (slot 2, 0x509D20, stdcall, ret 0xC): copies the item at the head; with the flag it takes the item; when the head reaches
 *   the count the vector is emptied.
 *   Save (slot 1, 0x50A0D0, ret 8): tag 0x221AE300, head, count, the 16-byte items through the stream's vtable +0x10, tag 0x221AE301.
 *   Load (slot 0, 0x509E60, ret 8): tag 0x221AE300, a check (0x10, 0x10), the head, the count; each item is read as 16 bytes (the
 *   stream's vtable +0x00) and pushed at the end; when the vector is full it grows (new size = size + (1, or size when size > 1), the
 *   items copied, the new item stored, the old block freed through 0x5AFEF6, first, last and end set); tag 0x221AE301.
 *   The original's first copy loop of the old items is never run by the compiled code and is left out.
 *   The helpers 0x50A1A0 and 0x50A1F0 are the CopyItems and FillItems statics; 0x50A170 is Items::Size (the same value as Count, eax
 *   returned) and 0x50A190 is DestroyItems (an empty bare ret 8). The rebuilt Load does not call them: their work is written out in the port.
 *   Layout: head at +4, vector at +8 (first +0xC, last +0x10, end +0x14).
 */

/*
 * CAIEventQueue.cpp - the AI's event queue (CAIEventQueue.hpp): a real class; Load, Save and Front are its virtual methods.
 * The stream (Save and Load) is called through its vtable as stdcall with the stream as the first argument:
 *   vtable +0x10  write bytes (stream, pointer, size)
 *   vtable +0x14  write a dword (stream, value)
 *   vtable +0x18  write a tag (stream, tag)
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ai/CAIEventQueue.hpp"
#include "io/stream/CMemStream.hpp"

using game::ai::CAIEventQueue;

namespace {

/* the chunk tags of the queue (the original's values) */
const uint32_t kSaveTagBegin = 0x221AE300;
const uint32_t kSaveTagEnd = 0x221AE301;

} /* namespace */

namespace game::ai {
/* 0x509C10 (thiscall, no stack arguments; ret 0; eax = this): the constructor. The vptr is set first, the items are empty (first,
   last and end zero), then the vector takes a block of 8 items. The original's check of an existing block (first != 0) is never
   taken: first was just set to zero. The byte it stores at +8 (the vector allocator's padding) is taken from an uninitialised stack
   byte and nothing reads it, so it is left alone. The original's delete of the null first is a no-op and is left out. The EH frame
   of the original only undoes a failed construction and is not reproduced. */
CAIEventQueue *CAIEventQueue::Construct()
{
    ::new (this) CAIEventQueue;
    items.first = nullptr;
    items.last = nullptr;
    items.end = nullptr;
    head = 0;

    CAIEventQueue::Item *block = static_cast<CAIEventQueue::Item *>(game_new(0x80));
    items.first = block;
    items.last = block;
    items.end = block + 8;
    return this;
}

/* 0x509D20 (ret 0xC): slot 2, Front. When the head is inside the items, the item at the head is copied to out; with
   consume set, the head moves on, and when it reaches the count the vector is emptied (last = first, head = 0). Returns
   false when there is no item at the head. */
bool CAIEventQueue::Front(CAIEventQueue::Item *out, uint8_t consume)
{
    const int32_t count = this->Count();
    if (static_cast<uint32_t>(this->head) >= static_cast<uint32_t>(count))
        return false;

    const CAIEventQueue::Item *item = this->items.first + this->head;
    for (int i = 0; i < 4; ++i)
        out->w[i] = item->w[i];

    if (consume != 0) {
        this->head += 1;
        if (this->head == count) {
            this->items.last = this->items.first;
            this->head = 0;
        }
    }
    return true;
}

/* 0x509DD0 (thiscall, one stack argument: consume; ret 4): Pop. When the head is inside the items (unsigned compare with the
   count), the address of the item at the head is the result; with consume != 0 the head is incremented. Otherwise (head >= count):
   when the head is not 0, last = first and head = 0; the result is null. The original's copy loop is never run (it compares a
   register with itself), so it is not reproduced. */
CAIEventQueue::Item *CAIEventQueue::Pop(uint8_t consume)
{
    const uint32_t count = static_cast<uint32_t>(this->Count());
    const uint32_t headIndex = static_cast<uint32_t>(this->head);
    if (headIndex < count) {
        Item *item = this->items.first + headIndex;
        if (consume != 0)
            this->head = static_cast<int32_t>(headIndex + 1);
        return item;
    }
    if (headIndex != 0) {
        this->items.last = this->items.first;
        this->head = 0;
    }
    return nullptr;
}

/* 0x50A0D0 (ret 8): slot 1, Save. The stream gets the tag 0x221AE300, the item size (0x10), the head, the count, each item
   (16 bytes), and the tag 0x221AE301. */
void CAIEventQueue::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kSaveTagBegin);
    stream << 0x10; /* the item size (the original writes it at 0x50A0E4, before the head) */
    stream << static_cast<uint32_t>(this->head);

    const int32_t count = this->Count();
    stream << static_cast<uint32_t>(count);
    for (int32_t i = 0; i < count; ++i)
        stream.WriteBytes(this->items.first + i, 0x10);

    stream.WriteTag(kSaveTagEnd);
}

/* 0x50A1A0 (stdcall, ret 0xC; first, last, dest): copies [first, last) to dest, one item (four dwords) per step, and returns
   dest advanced by the count. first == last returns dest unchanged. The original tests dest in each step: a null dest copies
   nothing but still advances. */
CAIEventQueue::Item *CAIEventQueue::CopyItems(const CAIEventQueue::Item *first, const CAIEventQueue::Item *last,
                                              CAIEventQueue::Item *dest)
{
    if (first == last)
        return dest;
    for (; first != last; ++first, ++dest) {
        if (dest != nullptr)
            *dest = *first;
    }
    return dest;
}

/* 0x50A1F0 (stdcall, ret 0xC; dest, count, value): stores count copies of *value at dest, one item per step. count 0 does
   nothing. The original tests dest in each step: a null dest copies nothing but still advances. */
void CAIEventQueue::FillItems(CAIEventQueue::Item *dest, uint32_t count, const CAIEventQueue::Item *value)
{
    for (; count != 0; --count, ++dest) {
        if (dest != nullptr)
            *dest = *value;
    }
}

/* 0x50A190 (stdcall, ret 8; begin, end): DestroyItems. The original is a bare ret 8: nothing is freed and nothing is written. */
void CAIEventQueue::DestroyItems(CAIEventQueue::Item *begin, CAIEventQueue::Item *end)
{
    (void)begin;
    (void)end;
}
} /* namespace game::ai */

/* 0x50A170 (thiscall, no stack arguments; ret 0; eax): thunk to Items::Size */
int32_t CC_THISCALL S4R_CAIEventQueue_Items_Size(const CAIEventQueue::Items *self)
{
    const int32_t size = self->Size();
    S4R_NO_TAIL_JUMP();
    return size;
}

/* 0x50DAA0 (thiscall, ret 8; returns first): thunk to CAIEventQueue::Items::EraseRange */
CAIEventQueue::Item *CC_THISCALL S4R_CAIEventQueue_Items_EraseRange(CAIEventQueue::Items *self, CAIEventQueue::Item *first, const CAIEventQueue::Item *last)
{
    CAIEventQueue::Item *const result = self->EraseRange(first, last);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50A190 (stdcall, ret 8): thunk to CAIEventQueue::DestroyItems */
void CC_STDCALL S4R_CAIEventQueue_DestroyItems(CAIEventQueue::Item *begin, CAIEventQueue::Item *end)
{
    CAIEventQueue::DestroyItems(begin, end);
    S4R_NO_TAIL_JUMP();
}

/*
 * 0x509E60 (slot 0, stdcall (self, stream), ret 8): the load, the mirror of the save. The vector is emptied (last = first) and
 * the head is cleared; tag 0x221AE300, a check (0x10, 0x10), the head (a dword), the count (a dword). Each item is read as
 * 16 bytes and pushed at the end: when there is room (end - last >= 1 item) it is stored at last; otherwise the vector grows.
 * Growth: a new block of size + grow items (grow = 1 when there is no storage, or when the size is 0 or 1; otherwise grow =
 * size), the items are copied, the new item is stored after them, the old block is freed (0x5AFEF6) and first, last and end
 * are set. Ends with tag 0x221AE301. The original's first copy loop of the old items (which the compiled code never runs,
 * because it compares the same value with itself) is left out.
 */
namespace {



} /* namespace */

namespace game::ai {
void CAIEventQueue::Load(io::stream::CMemStream &stream)
{
    using Item = game::ai::CAIEventQueue::Item;

    game::ai::CAIEventQueue::Items &v = this->items;
    v.last = v.first;
    this->head = 0;

    stream.ReadDwordExpect(0x221AE300);
    stream.ReadIndex(0x10, 0x10);
    this->head = static_cast<int32_t>(stream.ReadDword());
    int32_t count = static_cast<int32_t>(stream.ReadDword());

    Item temp = {{0, 0, 0, 0}};
    for (; count > 0; --count) {
        stream.Read(&temp, sizeof(Item));

        if (v.end - v.last >= 1) {
            /* room: the item goes at the end */
            *v.last = temp;
            ++v.last;
            continue;
        }

        /* no room: grow the storage */
        int32_t size = (v.first == nullptr) ? 0 : static_cast<int32_t>(v.last - v.first);
        int32_t grow = 1;
        if (v.first != nullptr && size > 1)
            grow = size;
        int32_t newCount = size + grow;

        Item *block = static_cast<Item *>(game_new(static_cast<uint32_t>(newCount) * sizeof(Item)));
        Item *dst = block;
        for (Item *p = v.first; p != v.last; ++p, ++dst)
            *dst = *p;
        *dst = temp;

        game_delete(v.first);
        v.first = block;
        v.end = block + newCount;
        v.last = block + size + 1;
    }

    stream.ReadDwordExpect(0x221AE301);
}
} /* namespace game::ai */

/* hook entry points: thin thunks to the members */
bool CC_STDCALL S4R_CAIEventQueue_Front(CAIEventQueue *self, CAIEventQueue::Item *out, uint8_t consume)
{
    const bool found = self->CAIEventQueue::Front(out, consume);
    S4R_NO_TAIL_JUMP();
    return found;
}
void CC_STDCALL S4R_CAIEventQueue_Save(CAIEventQueue *self, io::stream::CMemStream *stream)
{
    self->CAIEventQueue::Save(*stream);
    S4R_NO_TAIL_JUMP();
}
void CC_STDCALL S4R_CAIEventQueue_Load(CAIEventQueue *self, io::stream::CMemStream *stream)
{
    self->CAIEventQueue::Load(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x509DD0: thunk to CAIEventQueue::Pop (thiscall, one stack argument; ret 4) */
CAIEventQueue::Item *CC_THISCALL S4R_CAIEventQueue_Pop(CAIEventQueue *self, uint8_t consume)
{
    CAIEventQueue::Item *result = self->Pop(consume);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry points: the vector helpers of the original's Load (no object; the items are the arguments) */
CAIEventQueue::Item *CC_STDCALL S4R_CAIEventQueue_CopyItems(const CAIEventQueue::Item *first, const CAIEventQueue::Item *last, CAIEventQueue::Item *dest)
{
    CAIEventQueue::Item *result = CAIEventQueue::CopyItems(first, last, dest);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x509C10: thunk to CAIEventQueue::Construct (thiscall, no stack arguments; ret 0; eax = this) */
CAIEventQueue *CC_THISCALL S4R_CAIEventQueue_Construct(CAIEventQueue *self)
{
    CAIEventQueue *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_STDCALL S4R_CAIEventQueue_FillItems(CAIEventQueue::Item *dest, uint32_t count, const CAIEventQueue::Item *value)
{
    CAIEventQueue::FillItems(dest, count, value);
    S4R_NO_TAIL_JUMP();
}

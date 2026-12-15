/**
 * @file CAIEventQueue.cpp
 * @brief CAIEventQueue (namespace game::ai): Front (slot 2, 0x509D20) and Save (slot 1, 0x50A0D0).
 */

/*
 * CAIEventQueue.cpp - the AI's event queue (CAIEventQueue.hpp). Rebuilt: slot 2 (Front) and slot 1 (Save). Slot 0 (Load,
 * 0x509E60) stays original: it grows the vector with the helpers 0x50A1A0 (copy) and 0x50A1F0 (fill), not rebuilt.
 * The stream (Save) is called through its vtable as stdcall with the stream as the first argument:
 *   vtable +0x10  write bytes (stream, pointer, size)
 *   vtable +0x14  write a dword (stream, value)
 *   vtable +0x18  write a tag (stream, tag)
 */
#include "s4.h"
#include "game/ai/CAIEventQueue.hpp"

using game::ai::CAIEventQueue;

namespace {

/* the chunk tags of the queue (the original's values) */
const uint32_t kSaveTagBegin = 0x221AE300;
const uint32_t kSaveTagEnd = 0x221AE301;

/* the stream's vtable entries, stdcall with the stream first */
typedef void (CC_STDCALL *StreamWriteBytesFn)(void *stream, const void *data, uint32_t size);
typedef void (CC_STDCALL *StreamWriteDwordFn)(void *stream, uint32_t value);
typedef void (CC_STDCALL *StreamWriteTagFn)(void *stream, uint32_t tag);

template <typename Fn>
Fn StreamSlot(void *stream, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(stream);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} /* namespace */

namespace game::ai {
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

/* 0x50A0D0 (ret 8): slot 1, Save. The stream gets the tag 0x221AE300, the item size (0x10), the head, the count, each item
   (16 bytes), and the tag 0x221AE301. */
void CAIEventQueue::Save(void *stream)
{
    StreamWriteTagFn writeTag = StreamSlot<StreamWriteTagFn>(stream, 0x18);
    StreamWriteDwordFn writeDword = StreamSlot<StreamWriteDwordFn>(stream, 0x14);
    StreamWriteBytesFn writeBytes = StreamSlot<StreamWriteBytesFn>(stream, 0x10);

    writeTag(stream, kSaveTagBegin);
    writeDword(stream, 0x10); /* the item size (the original writes it at 0x50A0E4, before the head) */
    writeDword(stream, static_cast<uint32_t>(this->head));

    const int32_t count = this->Count();
    writeDword(stream, static_cast<uint32_t>(count));
    for (int32_t i = 0; i < count; ++i)
        writeBytes(stream, this->items.first + i, 0x10);

    writeTag(stream, kSaveTagEnd);
}
} /* namespace game::ai */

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

#define FUN_005B0242_Alloc ((void *(CC_CDECL *)(uint32_t))0x005B0242)
#define FUN_005AFEF6_Delete ((void (CC_CDECL *)(void *))0x005AFEF6)

typedef uint32_t (CC_STDCALL *QueueCheckFn)(void *stream, uint32_t a, uint32_t b);
typedef uint32_t (CC_STDCALL *QueueReadDwordFn)(void *stream);
typedef void (CC_STDCALL *QueueReadTagFn)(void *stream, uint32_t tag);
typedef void (CC_STDCALL *QueueReadBytesFn)(void *stream, void *data, uint32_t size);

template <typename Fn>
Fn QueueLoadSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} /* namespace */

namespace game::ai {
void CAIEventQueue::Load(void *stream)
{
    using Item = game::ai::CAIEventQueue::Item;
    QueueReadTagFn readTag = QueueLoadSlot<QueueReadTagFn>(stream, 0x0C);
    QueueCheckFn check = QueueLoadSlot<QueueCheckFn>(stream, 0x04);
    QueueReadDwordFn readDword = QueueLoadSlot<QueueReadDwordFn>(stream, 0x08);
    QueueReadBytesFn readBytes = QueueLoadSlot<QueueReadBytesFn>(stream, 0x00);

    game::ai::CAIEventQueue::Items &v = this->items;
    v.last = v.first;
    this->head = 0;

    readTag(stream, 0x221AE300);
    check(stream, 0x10, 0x10);
    this->head = static_cast<int32_t>(readDword(stream));
    int32_t count = static_cast<int32_t>(readDword(stream));

    Item temp = {{0, 0, 0, 0}};
    for (; count > 0; --count) {
        readBytes(stream, &temp, sizeof(Item));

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

        Item *block = static_cast<Item *>(FUN_005B0242_Alloc(static_cast<uint32_t>(newCount) * sizeof(Item)));
        Item *dst = block;
        for (Item *p = v.first; p != v.last; ++p, ++dst)
            *dst = *p;
        *dst = temp;

        FUN_005AFEF6_Delete(v.first);
        v.first = block;
        v.end = block + newCount;
        v.last = block + size + 1;
    }

    readTag(stream, 0x221AE301);
}
} /* namespace game::ai */

/* hook entry points: thin thunks to the members */
bool CC_STDCALL S4R_CAIEventQueue_Front(CAIEventQueue *self, CAIEventQueue::Item *out, uint8_t consume) { return self->Front(out, consume); }
void CC_STDCALL S4R_CAIEventQueue_Save(CAIEventQueue *self, void *stream) { self->Save(stream); }
void CC_STDCALL S4R_CAIEventQueue_Load(CAIEventQueue *self, void *stream) { self->Load(stream); }

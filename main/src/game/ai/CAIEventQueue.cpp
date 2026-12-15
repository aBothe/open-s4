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

/* 0x509D20 (ret 0xC): slot 2, Front. When the head is inside the items, the item at the head is copied to out; with
   consume set, the head moves on, and when it reaches the count the vector is emptied (last = first, head = 0). Returns
   false when there is no item at the head. */
bool CC_STDCALL S4R_CAIEventQueue_Front(CAIEventQueue *self, CAIEventQueue::Item *out, uint8_t consume)
{
    const int32_t count = self->Count();
    if (static_cast<uint32_t>(self->head) >= static_cast<uint32_t>(count))
        return false;

    const CAIEventQueue::Item *item = self->items.first + self->head;
    for (int i = 0; i < 4; ++i)
        out->w[i] = item->w[i];

    if (consume != 0) {
        self->head += 1;
        if (self->head == count) {
            self->items.last = self->items.first;
            self->head = 0;
        }
    }
    return true;
}

/* 0x50A0D0 (ret 8): slot 1, Save. The stream gets the tag 0x221AE300, the head, the count, each item (16 bytes), and
   the tag 0x221AE301. */
void CC_STDCALL S4R_CAIEventQueue_Save(CAIEventQueue *self, void *stream)
{
    StreamWriteTagFn writeTag = StreamSlot<StreamWriteTagFn>(stream, 0x18);
    StreamWriteDwordFn writeDword = StreamSlot<StreamWriteDwordFn>(stream, 0x14);
    StreamWriteBytesFn writeBytes = StreamSlot<StreamWriteBytesFn>(stream, 0x10);

    writeTag(stream, kSaveTagBegin);
    writeDword(stream, static_cast<uint32_t>(self->head));

    const int32_t count = self->Count();
    writeDword(stream, static_cast<uint32_t>(count));
    for (int32_t i = 0; i < count; ++i)
        writeBytes(stream, self->items.first + i, 0x10);

    writeTag(stream, kSaveTagEnd);
}

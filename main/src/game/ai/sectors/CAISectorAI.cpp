/**
 * @file CAISectorAI.cpp
 * @brief CAISectorAI (namespace game::ai): Load (slot 5, 0x5101D0) and Save (slot 6, 0x510270).
 */

/*
 * CAISectorAI.cpp - the AI of one sector (CAISectorAI.hpp). Rebuilt: Load and Save. The stream is called through its vtable
 * as stdcall with the stream first:
 *   vtable +0x00  read bytes (stream, pointer, size)
 *   vtable +0x04  check a dword with two arguments (stream, a, b); returns the value
 *   vtable +0x08  read a dword (stream)
 *   vtable +0x0C  read a tag (stream, tag)
 *   vtable +0x10  write bytes (stream, pointer, size)
 *   vtable +0x14  write a dword (stream, value)
 *   vtable +0x18  write a tag (stream, tag)
 * The embedded sub-objects and the items are called through their own vtables: the sub-object at +0x08 with its own address
 * only (slot 0 for Load, slot 1 for Save), the item and the sub-object at +0x5C with the stream (slot 0 for Load, slot 1 for
 * Save).
 */
#include "s4.h"
#include "game/ai/sectors/CAISectorAI.hpp"

using game::ai::sectors::CAISectorAI;

namespace {

const uint32_t kTagBegin = 0xA5920000;
const uint32_t kTagVersion2 = 0xA5920002;
const uint32_t kTagEnd = 0xA5920001;
const uint32_t kItemCount = 0xF;

typedef uint32_t (CC_STDCALL *StreamCheckFn)(void *stream, uint32_t a, uint32_t b);
typedef uint32_t (CC_STDCALL *StreamReadDwordFn)(void *stream);
typedef void (CC_STDCALL *StreamReadBytesFn)(void *stream, void *data, uint32_t size);
typedef void (CC_STDCALL *StreamTagFn)(void *stream, uint32_t tag);
typedef void (CC_STDCALL *StreamWriteDwordFn)(void *stream, uint32_t value);
typedef void (CC_STDCALL *StreamWriteBytesFn)(void *stream, const void *data, uint32_t size);
typedef void (CC_STDCALL *ObjectFn)(void *object);
typedef void (CC_STDCALL *PartStreamFn)(void *part, void *stream);

/* the vtable entry at byteOffset of obj (obj's first dword is its vtable pointer) */
template <typename Fn>
Fn VtableSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} /* namespace */

namespace game::ai::sectors {

/* 0x5101D0 (ret 8): slot 5, Load. The tag, a check (1, 1; its result is not used), the tag 2, the sub-object at +0x08 (slot
   0), a check (0, 15) giving the item count; each item reads a dword and, when it is not negative, loads (slot 0). Then the
   sub-object at +0x5C (slot 0 with the stream), a check (0x20, 0x20; not used), the 0x20 bytes of the block, the end tag. */
void CAISectorAI::Load(void *stream)
{
    StreamTagFn readTag = VtableSlot<StreamTagFn>(stream, 0x0C);
    StreamCheckFn check = VtableSlot<StreamCheckFn>(stream, 0x04);
    StreamReadDwordFn readDword = VtableSlot<StreamReadDwordFn>(stream, 0x08);
    StreamReadBytesFn readBytes = VtableSlot<StreamReadBytesFn>(stream, 0x00);

    readTag(stream, kTagBegin);
    check(stream, 1, 1);
    readTag(stream, kTagVersion2);

    void *sub08 = reinterpret_cast<char *>(this) + 0x08;
    VtableSlot<PartStreamFn>(sub08, 0)(sub08, stream);

    const int32_t count = static_cast<int32_t>(check(stream, 0, kItemCount));
    for (int32_t i = 0; i < count; ++i) {
        if (static_cast<int32_t>(readDword(stream)) >= 0) {
            void *item = this->items[i];
            VtableSlot<PartStreamFn>(item, 0)(item, stream);
        }
    }

    void *sub5C = reinterpret_cast<char *>(this) + 0x5C;
    VtableSlot<PartStreamFn>(sub5C, 0)(sub5C, stream);

    check(stream, 0x20, 0x20);
    readBytes(stream, this->block0E8, 0x20);
    readTag(stream, kTagEnd);
}

/* 0x510270 (ret 8): slot 6, Save. The tag, the dword 1, the tag 2, the sub-object at +0x08 (slot 1), the dword 15, then
   for each of the fifteen items: the dword max(field +0x0C, 0) and the item's save (slot 1), or the dword -1 for a null item;
   then the sub-object at +0x5C (slot 1 with the stream), the dword 0x20, the 0x20 bytes of the block, the end tag. */
void CAISectorAI::Save(void *stream)
{
    StreamTagFn writeTag = VtableSlot<StreamTagFn>(stream, 0x18);
    StreamWriteDwordFn writeDword = VtableSlot<StreamWriteDwordFn>(stream, 0x14);
    StreamWriteBytesFn writeBytes = VtableSlot<StreamWriteBytesFn>(stream, 0x10);

    writeTag(stream, kTagBegin);
    writeDword(stream, 1);
    writeTag(stream, kTagVersion2);

    void *sub08 = reinterpret_cast<char *>(this) + 0x08;
    VtableSlot<PartStreamFn>(sub08, 4)(sub08, stream);

    writeDword(stream, kItemCount);
    for (uint32_t i = 0; i < kItemCount; ++i) {
        void *item = this->items[i];
        if (item != nullptr) {
            const int32_t field = *reinterpret_cast<int32_t *>(reinterpret_cast<char *>(item) + 0x0C);
            writeDword(stream, field < 0 ? 0u : static_cast<uint32_t>(field));
            VtableSlot<PartStreamFn>(item, 4)(item, stream);
        } else {
            writeDword(stream, 0xFFFFFFFFu);
        }
    }

    void *sub5C = reinterpret_cast<char *>(this) + 0x5C;
    VtableSlot<PartStreamFn>(sub5C, 4)(sub5C, stream);

    writeDword(stream, 0x20);
    writeBytes(stream, this->block0E8, 0x20);
    writeTag(stream, kTagEnd);
}

/* 0x5104C0 (ret 0x14): slot 2. Writes the pair 0 and 0x20 through the last argument (the arguments before it are not read). */
void CAISectorAI::Slot2(uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t *out)
{
    (void)a1;
    (void)a2;
    (void)a3;
    (void)a4;
    out[0] = 0;
    out[1] = 0x20;
}

} /* namespace game::ai::sectors */

/* 0x5104E0 (ret 0xC): slot 3. Returns 0; the arguments are not read. */
#define FUN_005104F0_DtorBody ((void(CC_THISCALL *)(void *))0x005104F0)

namespace game::ai::sectors {

/* 0x5101B0 (slot 4, ret 4): scalar deleting destructor. Runs the base body 0x5104F0, then frees the object when bit 0 is set */
CAISectorAI *CAISectorAI::ScalarDtor(uint32_t flags)
{
    FUN_005104F0_DtorBody(this);
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x510410 (slot 0, ret 4): the deleting helper. If the pointer argument is not null, calls its vtable slot 4 with flag 1 */
void CAISectorAI::Slot0(void *p)
{
    if (p)
        reinterpret_cast<void(CC_THISCALL *)(void *, int32_t)>(VFUNC(p, 4))(p, 1);
}

uint32_t CAISectorAI::Slot3(uint32_t a, uint32_t b, uint32_t c)
{
    (void)a;
    (void)b;
    (void)c;
    return 0;
}

} /* namespace game::ai::sectors */

/* 0x5101D0: thunk to CAISectorAI::Load */
void CC_STDCALL S4R_CAISectorAI_Load(CAISectorAI *self, void *stream)
{
    self->Load(stream);
}

/* 0x510270: thunk to CAISectorAI::Save */
void CC_STDCALL S4R_CAISectorAI_Save(CAISectorAI *self, void *stream)
{
    self->Save(stream);
}

/* 0x5104C0: thunk to CAISectorAI::Slot2 */
void CC_THISCALL S4R_CAISectorAI_Slot2(CAISectorAI *self, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t *out)
{
    self->Slot2(a1, a2, a3, a4, out);
}

/* 0x5104E0: thunk to CAISectorAI::Slot3 */
uint32_t CC_THISCALL S4R_CAISectorAI_Slot3(CAISectorAI *self, uint32_t a, uint32_t b, uint32_t c)
{
    return self->Slot3(a, b, c);
}

/* 0x510410: thunk to CAISectorAI::Slot0 */
void CC_STDCALL S4R_CAISectorAI_Slot0(void *p)
{
    CAISectorAI::Slot0(p);
}

/* 0x5101B0: thunk to CAISectorAI::ScalarDtor */
CAISectorAI * CC_THISCALL S4R_CAISectorAI_ScalarDtor(CAISectorAI *self, uint32_t flags)
{
    return self->ScalarDtor(flags);
}

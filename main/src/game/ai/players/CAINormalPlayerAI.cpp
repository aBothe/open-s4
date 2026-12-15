/**
 * @file CAINormalPlayerAI.cpp
 * @brief CAINormalPlayerAI (namespace game::ai): Load (slot 0, 0x50DBA0) and Save (slot 1, 0x50DC40).
 */

/*
 * CAINormalPlayerAI.cpp - the normal AI of one player (CAINormalPlayerAI.hpp). Rebuilt: Load and Save. Calls kept as calls
 * to the original code:
 *   0x50D520  the base's Load (CAIPlayerAI, stdcall: this, stream)
 *   0x50D5E0  the base's Save (CAIPlayerAI, stdcall: this, stream)
 *   0x510330  the factory of a list object (cdecl: the secondary base at this-4, a flag; returns the object)
 * The stream is called through its vtable as stdcall with the stream first:
 *   vtable +0x04  check a dword with two arguments (stream, a, b); returns the value
 *   vtable +0x08  read a dword (stream)
 *   vtable +0x0C  read a tag (stream, tag)
 *   vtable +0x14  write a dword (stream, value)
 *   vtable +0x18  write a tag (stream, tag)
 * The list object's vtable: +0x14 load (object, stream), +0x18 save (object, stream). The secondary base's vtable: +8 is
 * called with ecx = this-4 when the list is empty on load.
 */
#include "s4.h"
#include "game/ai/players/CAINormalPlayerAI.hpp"

using game::ai::players::CAINormalPlayerAI;

namespace {

const uint32_t kTagLoadBegin = 0xA5912000;
const uint32_t kTagListBegin = 0xA5912002;
const uint32_t kTagEnd = 0xA5912001;

/* the original code of the base and the factory */
#define FUN_0050D520_BaseLoad   ((void (CC_STDCALL *)(void *self, void *stream))0x0050D520)
#define FUN_0050D5E0_BaseSave   ((void (CC_STDCALL *)(void *self, void *stream))0x0050D5E0)
#define FUN_00510330_Create     ((void *(CC_CDECL *)(void *secondary, uint32_t flag))0x00510330)

typedef uint32_t (CC_STDCALL *StreamCheckFn)(void *stream, uint32_t a, uint32_t b);
typedef uint32_t (CC_STDCALL *StreamReadDwordFn)(void *stream);
typedef void (CC_STDCALL *StreamTagFn)(void *stream, uint32_t tag);
typedef void (CC_STDCALL *StreamWriteDwordFn)(void *stream, uint32_t value);
typedef void (CC_STDCALL *PartStreamFn)(void *part, void *stream);

/* the vtable entry at byteOffset of obj (obj's first dword is its vtable pointer) */
template <typename Fn>
Fn VtableSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} /* namespace */

namespace game::ai::players {

/* 0x50DBA0 (ret 8): slot 0, Load. The tag, then a check (0, 1): when it is above zero the base is loaded, a tag, a
   dword n, and n list objects (each made by the factory and loaded); then the end tag. When the check is zero, the
   secondary base's vtable +8 runs and only the end tag follows. */
void CAINormalPlayerAI::Load(void *stream)
{
    StreamTagFn readTag = VtableSlot<StreamTagFn>(stream, 0x0C);
    StreamCheckFn check = VtableSlot<StreamCheckFn>(stream, 0x04);

    readTag(stream, kTagLoadBegin);
    const uint32_t present = check(stream, 0, 1);

    if (present > 0) {
        FUN_0050D520_BaseLoad(this, stream);
        readTag(stream, kTagListBegin);

        StreamReadDwordFn readDword = VtableSlot<StreamReadDwordFn>(stream, 0x08);
        const uint32_t listCount = readDword(stream);
        for (uint32_t i = 0; i < listCount; ++i) {
            /* the secondary base at this-4 is the factory's argument; the new object is loaded and listed */
            void *secondary = reinterpret_cast<char *>(this) - 4;
            void *object = FUN_00510330_Create(secondary, 0);
            PartStreamFn loadObject = VtableSlot<PartStreamFn>(object, 0x14);
            loadObject(object, stream);
            this->items[this->count] = object;
            this->count += 1;
        }
        readTag(stream, kTagEnd);
    } else {
        /* the secondary base's vtable +8, with ecx = this-4 (a thiscall with no arguments) */
        void *secondary = reinterpret_cast<char *>(this) - 4;
        void (CC_THISCALL *release)(void *self) = VtableSlot<void (CC_THISCALL *)(void *)>(secondary, 0x08);
        release(secondary);
        readTag(stream, kTagEnd);
    }
}

/* 0x50DC40 (ret 8): slot 1, Save. The dword 1, the base's Save, a tag, the count, each list object's save (vtable +0x18),
   then the end tag. */
void CAINormalPlayerAI::Save(void *stream)
{
    StreamTagFn writeTag = VtableSlot<StreamTagFn>(stream, 0x18);
    StreamWriteDwordFn writeDword = VtableSlot<StreamWriteDwordFn>(stream, 0x14);

    writeTag(stream, kTagLoadBegin);
    writeDword(stream, 1);
    FUN_0050D5E0_BaseSave(this, stream);
    writeTag(stream, kTagListBegin);

    writeDword(stream, static_cast<uint32_t>(this->count));
    for (int32_t i = 0; i < this->count; ++i) {
        void *object = this->items[i];
        PartStreamFn saveObject = VtableSlot<PartStreamFn>(object, 0x18);
        saveObject(object, stream);
    }

    writeTag(stream, kTagEnd);
}

} /* namespace game::ai::players */

/* 0x50DBA0: thunk to CAINormalPlayerAI::Load */
void CC_STDCALL S4R_CAINormalPlayerAI_Load(CAINormalPlayerAI *self, void *stream)
{
    self->Load(stream);
}

/* 0x50DC40: thunk to CAINormalPlayerAI::Save */
void CC_STDCALL S4R_CAINormalPlayerAI_Save(CAINormalPlayerAI *self, void *stream)
{
    self->Save(stream);
}

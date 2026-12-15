/**
 * @file CAIDarkTribePlayerAI.cpp
 * @brief CAIDarkTribePlayerAI (namespace game::ai): Load (slot 0, 0x50D790) and Save (slot 1, 0x50D840).
 */

/*
 * CAIDarkTribePlayerAI.cpp - the AI of one dark tribe player (CAIDarkTribePlayerAI.hpp). Rebuilt: Load and Save. Calls kept
 * as calls to the original code:
 *   0x50D520  the base's Load (CAIPlayerAI, stdcall: this, stream)
 *   0x50D5E0  the base's Save (CAIPlayerAI, stdcall: this, stream)
 *   0x5103A0  the factory of the list object (cdecl: the secondary base at this-4, the first dword +0x2A8)
 * The stream is called through its vtable as stdcall with the stream first:
 *   vtable +0x04  check a dword with two arguments (stream, a, b); returns the value
 *   vtable +0x08  read a dword (stream)
 *   vtable +0x0C  read a tag (stream, tag)
 *   vtable +0x14  write a dword (stream, value)
 *   vtable +0x18  write a tag (stream, tag)
 * The list object's vtable: +0x14 load (object, stream), +0x18 save (object, stream). The secondary base's vtable +8 is
 * called with ecx = this-4 (a thiscall with no arguments) when no list object is loaded.
 */
#include "s4.h"
#include "game/ai/players/CAIDarkTribePlayerAI.hpp"

using game::ai::players::CAIDarkTribePlayerAI;

namespace {

const uint32_t kTagBegin = 0xA5911000;
const uint32_t kTagVersion2 = 0xA5911002;
const uint32_t kTagEnd = 0xA5911001;

/* the original code of the base and the factory */
#define FUN_0050D520_BaseLoad   ((void (CC_STDCALL *)(void *self, void *stream))0x0050D520)
#define FUN_0050D5E0_BaseSave   ((void (CC_STDCALL *)(void *self, void *stream))0x0050D5E0)
#define FUN_005103A0_Create     ((void *(CC_CDECL *)(void *secondary, uint32_t value))0x005103A0)

typedef uint32_t (CC_STDCALL *StreamCheckFn)(void *stream, uint32_t a, uint32_t b);
typedef uint32_t (CC_STDCALL *StreamReadDwordFn)(void *stream);
typedef void (CC_STDCALL *StreamTagFn)(void *stream, uint32_t tag);
typedef void (CC_STDCALL *StreamWriteDwordFn)(void *stream, uint32_t value);
typedef void (CC_STDCALL *PartStreamFn)(void *part, void *stream);
typedef void (CC_THISCALL *ReleaseFn)(void *self);

/* the vtable entry at byteOffset of obj (obj's first dword is its vtable pointer) */
template <typename Fn>
Fn VtableSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} /* namespace */

namespace game::ai::players {

/* 0x50D790 (ret 8): slot 0, Load. The tag, a version (check 0..2). For a version other than 0 the base is loaded, a tag,
   two dwords (+0x2A8, +0x2AC). For version 2 or more a check (0..1) decides whether one list object is made by the factory
   and loaded. Then the end tag. The secondary base's release runs unless a list object was loaded. */
void CAIDarkTribePlayerAI::Load(void *stream)
{
    StreamTagFn readTag = VtableSlot<StreamTagFn>(stream, 0x0C);
    StreamCheckFn check = VtableSlot<StreamCheckFn>(stream, 0x04);
    StreamReadDwordFn readDword = VtableSlot<StreamReadDwordFn>(stream, 0x08);

    readTag(stream, kTagBegin);
    const uint32_t version = check(stream, 0, 2);
    bool releaseSecondary = true;

    if (version != 0) {
        FUN_0050D520_BaseLoad(this, stream);
        readTag(stream, kTagVersion2);
        this->value2A8 = readDword(stream);
        this->value2AC = readDword(stream);

        if (version != 1 && check(stream, 0, 1) != 0) {
            /* one list object: the secondary base at this-4 is the factory's argument, with the value at +0x2A8 */
            void *secondary = reinterpret_cast<char *>(this) - 4;
            void *object = FUN_005103A0_Create(secondary, this->value2A8);
            this->items[this->count] = object;
            this->count += 1;
            PartStreamFn loadObject = VtableSlot<PartStreamFn>(object, 0x14);
            loadObject(object, stream);
            releaseSecondary = false;
        }
    }

    readTag(stream, kTagEnd);

    if (releaseSecondary) {
        void *secondary = reinterpret_cast<char *>(this) - 4;
        ReleaseFn release = VtableSlot<ReleaseFn>(secondary, 0x08);
        release(secondary);
    }
}

/* 0x50D840 (ret 8): slot 1, Save. The tag, the dword 2, the base's Save, a tag, the two dwords (+0x2A8, +0x2AC). When the
   first dword and the count are both above zero: the dword 1 and the first list object's save (vtable +0x18); otherwise the
   dword 0. Then the end tag. */
void CAIDarkTribePlayerAI::Save(void *stream)
{
    StreamTagFn writeTag = VtableSlot<StreamTagFn>(stream, 0x18);
    StreamWriteDwordFn writeDword = VtableSlot<StreamWriteDwordFn>(stream, 0x14);

    writeTag(stream, kTagBegin);
    writeDword(stream, 2);
    FUN_0050D5E0_BaseSave(this, stream);
    writeTag(stream, kTagVersion2);
    writeDword(stream, this->value2A8);
    writeDword(stream, this->value2AC);

    if (static_cast<int32_t>(this->value2A8) > 0 && this->count > 0) {
        writeDword(stream, 1);
        void *object = this->items[0];
        PartStreamFn saveObject = VtableSlot<PartStreamFn>(object, 0x18);
        saveObject(object, stream);
    } else {
        writeDword(stream, 0);
    }

    writeTag(stream, kTagEnd);
}

} /* namespace game::ai::players */

/* 0x50D790: thunk to CAIDarkTribePlayerAI::Load */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Load(CAIDarkTribePlayerAI *self, void *stream)
{
    self->Load(stream);
}

/* 0x50D840: thunk to CAIDarkTribePlayerAI::Save */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Save(CAIDarkTribePlayerAI *self, void *stream)
{
    self->Save(stream);
}

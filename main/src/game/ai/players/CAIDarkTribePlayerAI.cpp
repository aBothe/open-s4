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
#include "game/ai/players/CAIPlayerAI.hpp"
#include "io/stream/CMemStream.hpp"

using game::ai::players::CAIDarkTribePlayerAI;

namespace {

const uint32_t kTagBegin = 0xA5911000;
const uint32_t kTagVersion2 = 0xA5911002;
const uint32_t kTagEnd = 0xA5911001;

/* the original code of the base and the factory */
#define FUN_0050D520_BaseLoad   ((void (CC_STDCALL *)(void *self, io::stream::CMemStream *stream))0x0050D520)
#define FUN_0050D5E0_BaseSave   ((void (CC_STDCALL *)(void *self, io::stream::CMemStream *stream))0x0050D5E0)
#define FUN_005103A0_Create     ((void *(CC_CDECL *)(void *secondary, uint32_t value))0x005103A0)

typedef void (CC_STDCALL *PartStreamFn)(void *part, io::stream::CMemStream *stream);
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
void CAIDarkTribePlayerAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagBegin);
    const uint32_t version = stream.ReadIndex(0, 2);
    bool releaseSecondary = true;

    if (version != 0) {
        FUN_0050D520_BaseLoad(this, &stream);
        stream.ReadDwordExpect(kTagVersion2);
        stream >> this->value2A8;
        stream >> this->value2AC;

        if (version != 1 && stream.ReadIndex(0, 1) != 0) {
            /* one list object: the secondary base at this-4 is the factory's argument, with the value at +0x2A8 */
            void *secondary = reinterpret_cast<char *>(this) - 4;
            void *object = FUN_005103A0_Create(secondary, this->value2A8);
            this->items[this->count] = object;
            this->count += 1;
            PartStreamFn loadObject = VtableSlot<PartStreamFn>(object, 0x14);
            loadObject(object, &stream);
            releaseSecondary = false;
        }
    }

    stream.ReadDwordExpect(kTagEnd);

    if (releaseSecondary) {
        void *secondary = reinterpret_cast<char *>(this) - 4;
        ReleaseFn release = VtableSlot<ReleaseFn>(secondary, 0x08);
        release(secondary);
    }
}

/* 0x50D840 (ret 8): slot 1, Save. The tag, the dword 2, the base's Save, a tag, the two dwords (+0x2A8, +0x2AC). When the
   first dword and the count are both above zero: the dword 1 and the first list object's save (vtable +0x18); otherwise the
   dword 0. Then the end tag. */
void CAIDarkTribePlayerAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBegin);
    stream << 2;
    FUN_0050D5E0_BaseSave(this, &stream);
    stream.WriteTag(kTagVersion2);
    stream << this->value2A8;
    stream << this->value2AC;

    if (static_cast<int32_t>(this->value2A8) > 0 && this->count > 0) {
        stream << 1;
        void *object = this->items[0];
        PartStreamFn saveObject = VtableSlot<PartStreamFn>(object, 0x18);
        saveObject(object, &stream);
    } else {
        stream << 0;
    }

    stream.WriteTag(kTagEnd);
}

} /* namespace game::ai::players */

/* 0x50D790: thunk to CAIDarkTribePlayerAI::Load */
/* 0x50DA20 (slot 5). The list offsets are those of the original code (see the header): count +0x48, items from +0x4C. */
namespace {
const uint32_t kSlot5Count = 0x48;
const uint32_t kSlot5Items = 0x4C;
}

void game::ai::players::CAIDarkTribePlayerAI::Slot5()
{
    reinterpret_cast<CAIPlayerAI *>(this)->NoOpSlot5();
    ((void (CC_THISCALL *)(void *))0x0050D380)(this);

    const uint32_t arg = value0C;
    uint32_t result = ((uint32_t (CC_CDECL *)(uint32_t, uint32_t))0x00508AF0)(arg, 0x32);
    value2AC = result;
    if (result != 0) {
        value2B0 = 0x32;
    } else {
        result = ((uint32_t (CC_CDECL *)(uint32_t, uint32_t))0x00508AF0)(arg, 0x33);
        value2AC = result;
        value2B0 = (result != 0) ? 0x33 : 0;
    }

    if (value2AC != 0) {
        void *obj = ((void *(CC_CDECL *)(void *, uint32_t))0x005103A0)(this, value2AC);
        char *base = reinterpret_cast<char *>(this);
        const uint32_t index = *reinterpret_cast<uint32_t *>(base + kSlot5Count);
        *reinterpret_cast<void **>(base + kSlot5Items + index * 4) = obj;
        *reinterpret_cast<uint32_t *>(base + kSlot5Count) = index + 1;
    }
}

void CC_STDCALL S4R_CAIDarkTribePlayerAI_Load(CAIDarkTribePlayerAI *self, io::stream::CMemStream *stream)
{
    self->Load(*stream);
}

/* 0x50D840: thunk to CAIDarkTribePlayerAI::Save */
/* 0x50DA20 (slot 5): thunk to CAIDarkTribePlayerAI::Slot5 (thiscall, ret 0) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_Slot5(CAIDarkTribePlayerAI *self)
{
    self->Slot5();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

void CC_STDCALL S4R_CAIDarkTribePlayerAI_Save(CAIDarkTribePlayerAI *self, io::stream::CMemStream *stream)
{
    self->Save(*stream);
}

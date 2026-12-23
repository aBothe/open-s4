/**
 * @file CAINormalPlayerAI.cpp
 * @brief CAINormalPlayerAI (namespace game::ai): vtable 0x5F6B80; Load, Save and Slot5 rebuilt.
 * @details
 *   Load (slot 0, 0x50DBA0) and Save (slot 1, 0x50DC40), both stdcall (object, stream), ret 8. Each calls the base CAIPlayerAI's Load
 *   or Save (0x50D520, 0x50D5E0, left original), then handles a list (count at +0x44, pointers from +0x48): Load makes each object with
 *   the factory 0x510330 and loads it through its vtable +0x14; Save writes the count and saves each through vtable +0x18. The
 *   empty-list branch calls the secondary base's vtable +8. The factory's arguments are inferred from its call site.
 *   Slot5 (0x50DCB0, thiscall, ret 0): calls the base no-op CAIPlayerAI::NoOpSlot5 (0x50D510) on this, then the helpers 0x50D380 and
 *   0x50CCE0 (thiscall, on this; called by address, not rebuilt).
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
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "s4.h"
#include "game/ai/players/CAINormalPlayerAI.hpp"
#include "game/ai/players/CAIPlayerAI.hpp"
#include "io/stream/CMemStream.hpp"

using game::ai::players::CAINormalPlayerAI;

namespace {

const uint32_t kTagLoadBegin = 0xA5912000;
const uint32_t kTagListBegin = 0xA5912002;
const uint32_t kTagEnd = 0xA5912001;

/* the original code of the base and the factory */

typedef void (CC_STDCALL *PartStreamFn)(void *part, io::stream::CMemStream *stream);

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
void CAINormalPlayerAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagLoadBegin);
    const uint32_t present = stream.ReadIndex(0, 1);

    if (present > 0) {
        S4R_CAIPlayerAI_Load(reinterpret_cast<game::ai::players::CAIPlayerAI *>(this), &stream);
        stream.ReadDwordExpect(kTagListBegin);

        const uint32_t listCount = stream.ReadDword();
        for (uint32_t i = 0; i < listCount; ++i) {
            /* the secondary base at this-4 is the factory's argument; the new object is loaded and listed */
            void *secondary = reinterpret_cast<char *>(this) - 4;
            void *object = game::ai::sectors::CAINormalSectorAI::Create(secondary, 0);
            PartStreamFn loadObject = VtableSlot<PartStreamFn>(object, 0x14);
            loadObject(object, &stream);
            this->items[this->count] = object;
            this->count += 1;
        }
        stream.ReadDwordExpect(kTagEnd);
    } else {
        /* the secondary base's vtable +8, with ecx = this-4 (a thiscall with no arguments) */
        void *secondary = reinterpret_cast<char *>(this) - 4;
        void (CC_THISCALL *release)(void *self) = VtableSlot<void (CC_THISCALL *)(void *)>(secondary, 0x08);
        release(secondary);
        stream.ReadDwordExpect(kTagEnd);
    }
}

/* 0x50DC40 (ret 8): slot 1, Save. The dword 1, the base's Save, a tag, the count, each list object's save (vtable +0x18),
   then the end tag. */
void CAINormalPlayerAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagLoadBegin);
    stream << 1;
    S4R_CAIPlayerAI_Save(reinterpret_cast<game::ai::players::CAIPlayerAI *>(this), &stream);
    stream.WriteTag(kTagListBegin);

    stream << static_cast<uint32_t>(this->count);
    for (int32_t i = 0; i < this->count; ++i) {
        void *object = this->items[i];
        PartStreamFn saveObject = VtableSlot<PartStreamFn>(object, 0x18);
        saveObject(object, &stream);
    }

    stream.WriteTag(kTagEnd);
}

} /* namespace game::ai::players */

/* 0x50DBA0: thunk to CAINormalPlayerAI::Load */
/* 0x50DCB0 (slot 5): the base no-op (0x50D510, called as CAIPlayerAI::NoOpSlot5 on this; the vptr is at offset 0 in both
   classes), then AddFreeObjectsToSlotList (0x50D380, a CAIPlayerAI member) and 0x50CCE0, thiscall on this, the latter called by address. */
void game::ai::players::CAINormalPlayerAI::Slot5()
{
    reinterpret_cast<CAIPlayerAI *>(this)->NoOpSlot5();
    reinterpret_cast<CAIPlayerAI *>(this)->AddFreeObjectsToSlotList();
    ((void (CC_THISCALL *)(void *))0x0050CCE0)(this);
}

void CC_STDCALL S4R_CAINormalPlayerAI_Load(CAINormalPlayerAI *self, io::stream::CMemStream *stream)
{
    self->Load(*stream);
}

/* 0x50DC40: thunk to CAINormalPlayerAI::Save */
void CC_STDCALL S4R_CAINormalPlayerAI_Save(CAINormalPlayerAI *self, io::stream::CMemStream *stream)
{
    self->Save(*stream);
}

/* 0x50DCB0 (slot 5): thunk to CAINormalPlayerAI::Slot5 (thiscall, ret 0) */
void CC_THISCALL S4R_CAINormalPlayerAI_Slot5(CAINormalPlayerAI *self)
{
    self->Slot5();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

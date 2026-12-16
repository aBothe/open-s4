/**
 * @file CAINormalSectorAI.cpp
 * @brief CAINormalSectorAI (namespace game::ai): Load (slot 5, 0x512E80) and Save (slot 6, 0x513070).
 */

/*
 * CAINormalSectorAI.cpp - the normal AI of one sector (CAINormalSectorAI.hpp). Rebuilt: Load and Save. Calls kept as calls to
 * the original CAISectorAI code (0x5101D0 Load, 0x510270 Save; the hooks of CAISectorAI.cpp redirect them). The stream is
 * called through its vtable as stdcall with the stream first:
 *   vtable +0x04  check a dword with two arguments (stream, a, b); returns the value
 *   vtable +0x0C  read a tag (stream, tag)
 *   vtable +0x14  write a dword (stream, value)
 *   vtable +0x18  write a tag (stream, tag)
 * The embedded sub-objects are called through their own vtables as stdcall (the object, then the stream): Load through slot 0
 * (group 1) and slot 3 (group 2); Save through slot 1 (group 1) and slot 4 (group 2).
 */
#include "s4.h"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "io/stream/CMemStream.hpp"

using game::ai::sectors::CAINormalSectorAI;

namespace {

const uint32_t kTagBegin = 0xA5922000;
const uint32_t kTagBase = 0xA5920002;
const uint32_t kTagEnd = 0xA5922001;

/* the sub-objects of the two groups, in the order of the original code */
const uint32_t kGroup1[] = {
    0x108, 0x294, 0x420, 0x5AC, 0x738, 0x8C4, 0x914, 0x964, 0x9B4, 0xA04, 0xA54, 0xAA4};
const uint32_t kGroup2[] = {
    0xAF4, 0xB44, 0xB70, 0xB98, 0xBC0, 0xBE8, 0xC14, 0xC3C, 0xC84, 0xCB0, 0xCD8, 0xD00, 0xD28};

/* the original code of the base CAISectorAI (its hooks redirect these to the rebuilt code) */
#define FUN_005101D0_BaseLoad ((void (CC_STDCALL *)(void *self, io::stream::CMemStream *stream))0x005101D0)
#define FUN_00510270_BaseSave ((void (CC_STDCALL *)(void *self, io::stream::CMemStream *stream))0x00510270)

typedef void (CC_STDCALL *PartStreamFn)(void *part, io::stream::CMemStream *stream);

/* the vtable entry at byteOffset of obj (obj's first dword is its vtable pointer) */
template <typename Fn>
Fn VtableSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} /* namespace */

namespace game::ai::sectors {

/* 0x512E80 (ret 8): slot 5, Load. The tag, a check (1, 1; not used), the base's Load, the tag 2, the group 1 sub-objects
   (slot 0), the group 2 sub-objects (slot 3), the end tag. */
void CAINormalSectorAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagBegin);
    stream.ReadIndex(1, 1);
    FUN_005101D0_BaseLoad(this, &stream);
    stream.ReadDwordExpect(kTagBase);

    char *base = reinterpret_cast<char *>(this);
    for (uint32_t off : kGroup1) {
        void *part = base + off;
        VtableSlot<PartStreamFn>(part, 0x00)(part, &stream);
    }
    for (uint32_t off : kGroup2) {
        void *part = base + off;
        VtableSlot<PartStreamFn>(part, 0x0C)(part, &stream);
    }

    stream.ReadDwordExpect(kTagEnd);
}

/* 0x513070 (ret 8): slot 6, Save. The tag, the dword 1, the base's Save, the tag 2, the group 1 sub-objects (slot 1), the
   group 2 sub-objects (slot 4), the end tag. */
void CAINormalSectorAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBegin);
    stream << 1;
    FUN_00510270_BaseSave(this, &stream);
    stream.WriteTag(kTagBase);

    char *base = reinterpret_cast<char *>(this);
    for (uint32_t off : kGroup1) {
        void *part = base + off;
        VtableSlot<PartStreamFn>(part, 0x04)(part, &stream);
    }
    for (uint32_t off : kGroup2) {
        void *part = base + off;
        VtableSlot<PartStreamFn>(part, 0x10)(part, &stream);
    }

    stream.WriteTag(kTagEnd);
}

/* 0x512CC0 (slot 9): mov al, 1; ret: returns true */
bool CAINormalSectorAI::Slot9()
{
    return true;
}

} /* namespace game::ai::sectors */

/* 0x512E80: thunk to CAINormalSectorAI::Load */
void CC_STDCALL S4R_CAINormalSectorAI_Load(CAINormalSectorAI *self, io::stream::CMemStream *stream)
{
    self->Load(*stream);
}

/* 0x513070: thunk to CAINormalSectorAI::Save */
void CC_STDCALL S4R_CAINormalSectorAI_Save(CAINormalSectorAI *self, io::stream::CMemStream *stream)
{
    self->Save(*stream);
}

/* 0x512CC0 (slot 9): thunk to CAINormalSectorAI::Slot9 (thiscall, ret 0) */
bool CC_THISCALL S4R_CAINormalSectorAI_Slot9(CAINormalSectorAI *self)
{
    return self->Slot9();
}

/**
 * @file CAIDarkTribeSectorAI.cpp
 * @brief CAIDarkTribeSectorAI (namespace game::ai): Load (slot 5, 0x5116B0) and Save (slot 6, 0x511780).
 */

/*
 * CAIDarkTribeSectorAI.cpp - the dark tribe AI of one sector (CAIDarkTribeSectorAI.hpp). Rebuilt: Load and Save. Calls kept as
 * calls to the original CAISectorAI code (0x5101D0 Load, 0x510270 Save; the hooks of CAISectorAI.cpp redirect them). The
 * stream is called through its vtable as stdcall with the stream first:
 *   vtable +0x04  check a dword with two arguments (stream, a, b); returns the value
 *   vtable +0x0C  read a tag (stream, tag)
 *   vtable +0x14  write a dword (stream, value)
 *   vtable +0x18  write a tag (stream, tag)
 * The eight embedded sub-objects are called through their own vtables as stdcall (the object, then the stream): Load through
 * slot 3, Save through slot 4.
 */
#include "s4.h"
#include "game/ai/sectors/CAIDarkTribeSectorAI.hpp"
#include "io/stream/CMemStream.hpp"

using game::ai::sectors::CAIDarkTribeSectorAI;

namespace {

const uint32_t kTagBegin = 0xA5921000;
const uint32_t kTagBase = 0xA5920002;
const uint32_t kTagEnd = 0xA5921001;

/* the sub-objects, in the order of the original code */
const uint32_t kParts[] = {0x108, 0x14C, 0x174, 0x19C, 0x1C4, 0x214, 0x1EC, 0x240};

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

/* 0x5116B0 (ret 8): slot 5, Load. The tag, a check (1, 1; not used), the base's Load, the tag 2, the eight sub-objects
   (slot 3), the end tag. */
void CAIDarkTribeSectorAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagBegin);
    stream.ReadIndex(1, 1);
    FUN_005101D0_BaseLoad(this, &stream);
    stream.ReadDwordExpect(kTagBase);

    char *base = reinterpret_cast<char *>(this);
    for (uint32_t off : kParts) {
        void *part = base + off;
        VtableSlot<PartStreamFn>(part, 0x0C)(part, &stream);
    }

    stream.ReadDwordExpect(kTagEnd);
}

/* 0x511780 (ret 8): slot 6, Save. The tag, the dword 1, the base's Save, the tag 2, the eight sub-objects (slot 4), the end
   tag. */
void CAIDarkTribeSectorAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBegin);
    stream << 1;
    FUN_00510270_BaseSave(this, &stream);
    stream.WriteTag(kTagBase);

    char *base = reinterpret_cast<char *>(this);
    for (uint32_t off : kParts) {
        void *part = base + off;
        VtableSlot<PartStreamFn>(part, 0x10)(part, &stream);
    }

    stream.WriteTag(kTagEnd);
}

} /* namespace game::ai::sectors */

/* 0x5116B0: thunk to CAIDarkTribeSectorAI::Load */
/* 0x511A90 (slot 1): 0x510480 on the object (thiscall, no arguments), then vtable slot 1 of the pointer stored at +0x414 */
void game::ai::sectors::CAIDarkTribeSectorAI::Slot0(void *obj)
{
    /* 0x510410: a non-null obj gets its vtable slot 4 called with the argument 1 (thiscall, ecx = obj, the callee pops it) */
    if (obj == 0)
        return;
    void **vtable = *reinterpret_cast<void ***>(obj);
    ((void (CC_THISCALL *)(void *, uint32_t))vtable[4])(obj, 1);
}

/* 0x511AB0 (slot 10): the record's first dword picks the case: 0x14 calls 0x510440 on this with record[2]; 0x1B calls 0x5027A0 on the
 * embedded object at +0x108 (the first argument is 1 << record[2] >> 1 when record[2] is above zero, else 0; then record[3] and 1);
 * 0x1D calls vtable slot 6 of the object at +0x414 (ecx = the object, which is also its first stack argument; then record[1],
 * record[2] and record[3] != 0). Any other type returns false. */
bool game::ai::sectors::CAIDarkTribeSectorAI::Slot10(const uint32_t *record)
{
    const uint32_t type = record[0];
    if (type == 0x14) {
        ((void (CC_THISCALL *)(void *, uint32_t))0x00510440)(this, record[2]);
        return true;
    }
    if (type == 0x1B) {
        const int32_t a = static_cast<int32_t>(record[2]);
        const uint32_t b = record[3];
        /* the shift count is masked to 5 bits, as the x86 shl does */
        const uint32_t first = a <= 0 ? 0u : static_cast<uint32_t>(static_cast<int32_t>(1u << (a & 31)) >> 1);
        ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x005027A0)(reinterpret_cast<char *>(this) + kPart108, first, b, 1u);
        return true;
    }
    if (type == 0x1D) {
        void *part = *reinterpret_cast<void **>(reinterpret_cast<char *>(this) + kPart414);
        void **vtable = *reinterpret_cast<void ***>(part);
        const uint32_t flag = record[3] != 0 ? 1u : 0u;
        ((void (CC_THISCALL *)(void *, void *, uint32_t, uint32_t, uint32_t))vtable[6])(part, part, record[1], record[2], flag);
        return true;
    }
    return false;
}

void game::ai::sectors::CAIDarkTribeSectorAI::Slot8()
{
    /* 0x511520: a plain return */
}

bool game::ai::sectors::CAIDarkTribeSectorAI::Slot9()
{
    /* 0x511530: returns false */
    return false;
}

void game::ai::sectors::CAIDarkTribeSectorAI::Slot1()
{
    ((void (CC_THISCALL *)(void *))0x00510480)(this);
    /* the original loads the part's vtable into ecx and calls [ecx+4] with the part as the one stack argument: the vtable is the ecx value */
    void *part = *reinterpret_cast<void **>(reinterpret_cast<char *>(this) + kPart414); /* a pointer stored at +0x414 */
    void **vtable = *reinterpret_cast<void ***>(part);
    ((void (CC_THISCALL *)(void *, void *))vtable[1])(vtable, part);
}

void CC_STDCALL S4R_CAIDarkTribeSectorAI_Load(CAIDarkTribeSectorAI *self, io::stream::CMemStream *stream)
{
    self->Load(*stream);
}

/* 0x511780: thunk to CAIDarkTribeSectorAI::Save */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Save(CAIDarkTribeSectorAI *self, io::stream::CMemStream *stream)
{
    self->Save(*stream);
}

/* 0x511A90 (slot 1): thunk to CAIDarkTribeSectorAI::Slot1 (stdcall, the object first, ret 4) */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Slot1(CAIDarkTribeSectorAI *self)
{
    self->Slot1();
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x511520 (slot 8): thunk to CAIDarkTribeSectorAI::Slot8 (thiscall, ret 0) */
void CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot8(CAIDarkTribeSectorAI *self)
{
    self->Slot8();
}

/* 0x511530 (slot 9): thunk to CAIDarkTribeSectorAI::Slot9 (thiscall, ret 0) */
bool CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot9(CAIDarkTribeSectorAI *self)
{
    return self->Slot9();
}

/* 0x510410 (slot 0): thunk to CAIDarkTribeSectorAI::Slot0 (stdcall, the object first, ret 4) */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Slot0(void *obj)
{
    CAIDarkTribeSectorAI::Slot0(obj);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x511AB0 (slot 10): thunk to CAIDarkTribeSectorAI::Slot10 (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CAIDarkTribeSectorAI_Slot10(CAIDarkTribeSectorAI *self, const uint32_t *record)
{
    return self->Slot10(record);
}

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

using game::ai::sectors::CAIDarkTribeSectorAI;

namespace {

const uint32_t kTagBegin = 0xA5921000;
const uint32_t kTagBase = 0xA5920002;
const uint32_t kTagEnd = 0xA5921001;

/* the sub-objects, in the order of the original code */
const uint32_t kParts[] = {0x108, 0x14C, 0x174, 0x19C, 0x1C4, 0x214, 0x1EC, 0x240};

/* the original code of the base CAISectorAI (its hooks redirect these to the rebuilt code) */
#define FUN_005101D0_BaseLoad ((void (CC_STDCALL *)(void *self, void *stream))0x005101D0)
#define FUN_00510270_BaseSave ((void (CC_STDCALL *)(void *self, void *stream))0x00510270)

typedef uint32_t (CC_STDCALL *StreamCheckFn)(void *stream, uint32_t a, uint32_t b);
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

namespace game::ai::sectors {

/* 0x5116B0 (ret 8): slot 5, Load. The tag, a check (1, 1; not used), the base's Load, the tag 2, the eight sub-objects
   (slot 3), the end tag. */
void CAIDarkTribeSectorAI::Load(void *stream)
{
    StreamTagFn readTag = VtableSlot<StreamTagFn>(stream, 0x0C);
    StreamCheckFn check = VtableSlot<StreamCheckFn>(stream, 0x04);

    readTag(stream, kTagBegin);
    check(stream, 1, 1);
    FUN_005101D0_BaseLoad(this, stream);
    readTag(stream, kTagBase);

    char *base = reinterpret_cast<char *>(this);
    for (uint32_t off : kParts) {
        void *part = base + off;
        VtableSlot<PartStreamFn>(part, 0x0C)(part, stream);
    }

    readTag(stream, kTagEnd);
}

/* 0x511780 (ret 8): slot 6, Save. The tag, the dword 1, the base's Save, the tag 2, the eight sub-objects (slot 4), the end
   tag. */
void CAIDarkTribeSectorAI::Save(void *stream)
{
    StreamTagFn writeTag = VtableSlot<StreamTagFn>(stream, 0x18);
    StreamWriteDwordFn writeDword = VtableSlot<StreamWriteDwordFn>(stream, 0x14);

    writeTag(stream, kTagBegin);
    writeDword(stream, 1);
    FUN_00510270_BaseSave(this, stream);
    writeTag(stream, kTagBase);

    char *base = reinterpret_cast<char *>(this);
    for (uint32_t off : kParts) {
        void *part = base + off;
        VtableSlot<PartStreamFn>(part, 0x10)(part, stream);
    }

    writeTag(stream, kTagEnd);
}

} /* namespace game::ai::sectors */

/* 0x5116B0: thunk to CAIDarkTribeSectorAI::Load */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Load(CAIDarkTribeSectorAI *self, void *stream)
{
    self->Load(stream);
}

/* 0x511780: thunk to CAIDarkTribeSectorAI::Save */
void CC_STDCALL S4R_CAIDarkTribeSectorAI_Save(CAIDarkTribeSectorAI *self, void *stream)
{
    self->Save(stream);
}

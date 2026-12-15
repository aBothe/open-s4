/**
 * @file CAIPlayerAI.cpp
 * @brief CAIPlayerAI (namespace game::ai): Load (slot 0, 0x50D520) and Save (slot 1, 0x50D5E0).
 */

/*
 * CAIPlayerAI.cpp - the AI of one player (CAIPlayerAI.hpp). Rebuilt: Load and Save, the stream's tags and the version, and
 * the calls of the eight sub-objects. The sub-objects are called through their own vtables as stdcall (the object, then
 * the stream). The stream is called through its vtable as stdcall with the stream first:
 *   vtable +0x04  check or read a dword with two arguments (stream, a, b); returns the value
 *   vtable +0x0C  read a tag (stream, tag)
 *   vtable +0x10  write bytes (stream, pointer, size)   (only the sub-object G is saved this way)
 *   vtable +0x14  write a dword (stream, value)
 *   vtable +0x18  write a tag (stream, tag)
 * Load's sub-objects: vtable +0 for the parts A to F and H, +0xC for the part G (F, G and H only at version 2 or more);
 * Save's: +4 for the parts A to F and H, +0x10 for G.
 */
#include "s4.h"
#include "game/ai/players/CAIPlayerAI.hpp"

using game::ai::players::CAIPlayerAI;

namespace {

const uint32_t kTagBegin = 0xA5910000;
const uint32_t kTagVersion2 = 0xA5910002;
const uint32_t kTagEnd = 0xA5910001;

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

/* the sub-object at offset of the player */
void *Part(CAIPlayerAI *self, uint32_t offset)
{
    return reinterpret_cast<char *>(self) + offset;
}

} /* namespace */

namespace game::ai::players {

/* 0x50D520 (ret 8): slot 0, Load. Tag, version (1 or 2), tag, the parts A to F (vtable +0), and, for version 2 or more,
   the parts G (vtable +0xC) and H (vtable +0); then the end tag. */
void CAIPlayerAI::Load(void *stream)
{
    StreamTagFn readTag = VtableSlot<StreamTagFn>(stream, 0x0C);
    StreamCheckFn readVersion = VtableSlot<StreamCheckFn>(stream, 0x04);

    readTag(stream, kTagBegin);
    const uint32_t version = readVersion(stream, 1, 2);
    readTag(stream, kTagVersion2);

    const uint32_t partsAtoE[] = { CAIPlayerAI::kPartA, CAIPlayerAI::kPartB, CAIPlayerAI::kPartC,
                                   CAIPlayerAI::kPartD, CAIPlayerAI::kPartE };
    for (uint32_t offset : partsAtoE) {
        void *part = Part(this, offset);
        VtableSlot<PartStreamFn>(part, 0x00)(part, stream);
    }

    if (version >= 2) {
        void *partF = Part(this, CAIPlayerAI::kPartF);
        VtableSlot<PartStreamFn>(partF, 0x00)(partF, stream);
        void *partG = Part(this, CAIPlayerAI::kPartG);
        VtableSlot<PartStreamFn>(partG, 0x0C)(partG, stream);
        void *partH = Part(this, CAIPlayerAI::kPartH);
        VtableSlot<PartStreamFn>(partH, 0x00)(partH, stream);
    }

    readTag(stream, kTagEnd);
}

/* 0x50D5E0 (ret 8): slot 1, Save. Tag, version 2, tag, the parts A to F, G and H (vtable +4, G with +0x10), then the end
   tag. */
void CAIPlayerAI::Save(void *stream)
{
    StreamTagFn writeTag = VtableSlot<StreamTagFn>(stream, 0x18);
    StreamWriteDwordFn writeDword = VtableSlot<StreamWriteDwordFn>(stream, 0x14);

    writeTag(stream, kTagBegin);
    writeDword(stream, 2);
    writeTag(stream, kTagVersion2);

    const uint32_t partsA[] = { CAIPlayerAI::kPartA, CAIPlayerAI::kPartB, CAIPlayerAI::kPartC,
                                CAIPlayerAI::kPartD, CAIPlayerAI::kPartE, CAIPlayerAI::kPartF };
    for (uint32_t offset : partsA) {
        void *part = Part(this, offset);
        VtableSlot<PartStreamFn>(part, 0x04)(part, stream);
    }

    void *partG = Part(this, CAIPlayerAI::kPartG);
    VtableSlot<PartStreamFn>(partG, 0x10)(partG, stream);
    void *partH = Part(this, CAIPlayerAI::kPartH);
    VtableSlot<PartStreamFn>(partH, 0x04)(partH, stream);

    writeTag(stream, kTagEnd);
}

} /* namespace game::ai::players */

/* 0x50D520: thunk to CAIPlayerAI::Load */
void CC_STDCALL S4R_CAIPlayerAI_Load(CAIPlayerAI *self, void *stream)
{
    self->Load(stream);
}

/* 0x50D5E0: thunk to CAIPlayerAI::Save */
void CC_STDCALL S4R_CAIPlayerAI_Save(CAIPlayerAI *self, void *stream)
{
    self->Save(stream);
}

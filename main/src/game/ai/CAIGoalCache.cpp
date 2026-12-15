/**
 * @file CAIGoalCache.cpp
 * @brief CAIGoalCache (namespace game::ai): Load (slot 0, 0x50B720) and Save (slot 1, 0x50B770).
 */

/*
 * CAIGoalCache.cpp - the AI's goal cache (CAIGoalCache.hpp). Rebuilt: both virtual slots. The stream is called through its
 * vtable as stdcall with the stream first:
 *   vtable +0x04  check or read a dword with two arguments (stream, a, b); the last call of Load returns the dword
 *   vtable +0x00  read bytes (stream, pointer, size)
 *   vtable +0x10  write bytes (stream, pointer, size)
 *   vtable +0x14  write a dword (stream, value)
 */
#include "s4.h"
#include "game/ai/CAIGoalCache.hpp"

using game::ai::CAIGoalCache;

namespace {

typedef uint32_t (CC_STDCALL *StreamCheckFn)(void *stream, uint32_t a, uint32_t b);
typedef void (CC_STDCALL *StreamReadBytesFn)(void *stream, void *data, uint32_t size);
typedef void (CC_STDCALL *StreamWriteBytesFn)(void *stream, const void *data, uint32_t size);
typedef void (CC_STDCALL *StreamWriteDwordFn)(void *stream, uint32_t value);

template <typename Fn>
Fn StreamSlot(void *stream, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(stream);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

const uint32_t kBlockSize = 0x180;

} /* namespace */

namespace game::ai {
/* 0x50B720 (ret 8): slot 0, Load. The stream's checks are (1, 1), (0x20, 0x20) and (0xC, 0xC); the dword is read with
   (0, 0x20) into +4 (the original pushes 0x20, then 0, so the stack arguments are 0 then 0x20), then the block of 0x180
   bytes is read into +8. */
void CAIGoalCache::Load(void *stream)
{
    StreamCheckFn check = StreamSlot<StreamCheckFn>(stream, 0x04);
    StreamReadBytesFn readBytes = StreamSlot<StreamReadBytesFn>(stream, 0x00);

    check(stream, 1, 1);
    check(stream, 0x20, 0x20);
    check(stream, 0xC, 0xC);
    this->value4 = check(stream, 0, 0x20);
    readBytes(stream, this->block, kBlockSize);
}

/* 0x50B770 (ret 8): slot 1, Save. The stream gets the values 1, 0x20, 0xC and the dword at +4, then the block of 0x180
   bytes from +8. */
void CAIGoalCache::Save(void *stream)
{
    StreamWriteDwordFn writeDword = StreamSlot<StreamWriteDwordFn>(stream, 0x14);
    StreamWriteBytesFn writeBytes = StreamSlot<StreamWriteBytesFn>(stream, 0x10);

    writeDword(stream, 1);
    writeDword(stream, 0x20);
    writeDword(stream, 0xC);
    writeDword(stream, this->value4);
    writeBytes(stream, this->block, kBlockSize);
}
} /* namespace game::ai */

/* hook entry points: thin thunks to the members */
void CC_STDCALL S4R_CAIGoalCache_Load(CAIGoalCache *self, void *stream) { self->Load(stream); }
void CC_STDCALL S4R_CAIGoalCache_Save(CAIGoalCache *self, void *stream) { self->Save(stream); }

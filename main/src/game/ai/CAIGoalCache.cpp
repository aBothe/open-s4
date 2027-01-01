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
#include "msvc6.h"
#include "game/ai/CAIGoalCache.hpp"
#include "io/stream/CMemStream.hpp"

using game::ai::CAIGoalCache;

namespace {


const uint32_t kBlockSize = 0x180;

} /* namespace */

namespace game::ai {
/* 0x50B720 (ret 8): slot 0, Load. The stream's checks are (1, 1), (0x20, 0x20) and (0xC, 0xC); the dword is read with
   (0, 0x20) into +4 (the original pushes 0x20, then 0, so the stack arguments are 0 then 0x20), then the block of 0x180
   bytes is read into +8. */
void CC_STDCALL CAIGoalCache::Load(io::stream::CMemStream &stream)
{
    stream.ReadIndex(1, 1);
    stream.ReadIndex(0x20, 0x20);
    stream.ReadIndex(0xC, 0xC);
    this->value4 = stream.ReadIndex(0, 0x20);
    stream.Read(this->block, kBlockSize);
}

/* 0x50B770 (ret 8): slot 1, Save. The stream gets the values 1, 0x20, 0xC and the dword at +4, then the block of 0x180
   bytes from +8. */
void CC_STDCALL CAIGoalCache::Save(io::stream::CMemStream &stream)
{
    stream << 1;
    stream << 0x20;
    stream << 0xC;
    stream << this->value4;
    stream.WriteBytes(this->block, kBlockSize);
}
} /* namespace game::ai */

/* hook entry points: thin thunks to the members */
void CC_STDCALL S4R_CAIGoalCache_Load(CAIGoalCache *self, io::stream::CMemStream *stream)
{
    self->CAIGoalCache::Load(*stream);
    S4R_NO_TAIL_JUMP();
}
void CC_STDCALL S4R_CAIGoalCache_Save(CAIGoalCache *self, io::stream::CMemStream *stream)
{
    self->CAIGoalCache::Save(*stream);
    S4R_NO_TAIL_JUMP();
}

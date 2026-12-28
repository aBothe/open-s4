/*
 * SoundEngineCore_Queue.cpp - the playlist queue part of SoundEngineCore. Names are guesses from the listing. The S4R_ function at
 * the bottom is the hook entry point.
 */
#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "SoundEngineCore.hpp"

namespace engine::soundengine {
namespace {

/* the original that stays in the DLL: the stream rewind of a SoundPlaylist (thiscall, no argument; ret 0; it is called with the
 * queue as this) */
constexpr uintptr_t kRewindPlaylistStreamAddress = 0x19002C5C;

} // namespace

/* 0x19002A17 (thiscall, no argument, ret 0): a tail jump. The queue (SoundPlaylist at +0x38) gets the stream rewind. */
void SoundEngineCore::RewindQueueStream()
{
    reinterpret_cast<void(CC_THISCALL *)(void *)>(kRewindPlaylistStreamAddress)(queue);
}

CC_THISCALL void S4R_SoundEngineCore_RewindQueueStream(SoundEngineCore *self) { self->RewindQueueStream(); }

} // namespace engine::soundengine

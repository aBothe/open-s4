/*
 * SoundEngineCore_Lifetime.cpp - the destructor part of SoundEngineCore (the part of SoundEngineCore.cpp that releases the
 * sound card array and the playlist queue). Names are guesses from the listings. The S4R_ functions at the bottom are the
 * hook entry points.
 */
#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "SoundEngineCore.hpp"
#include "SoundEngineImports.hpp"

namespace engine::soundengine {
namespace {

/* the original functions that stay in the DLL (called at their addresses) */
constexpr uintptr_t kDestructStepAddress = 0x19001D69;     /* thiscall, no argument; ret 0 */
constexpr uintptr_t kSoundCardArrayDeleteAddress = 0x19001705; /* thiscall, flags argument; ret 4 */

} // namespace

/* 0x190016D2 (thiscall, no argument, ret 0): the destructor body. The vtable is stored, the first step (0x19001D69) runs, then the
 * playlist queue is deleted through its vtable slot 0 with flags 3 (the array delete of 0x190024C3), and the sound card array
 * through 0x19001705 with flags 3. */
void SoundEngineCore::Destruct()
{
    vtable = reinterpret_cast<void *>(0x190051B8);
    reinterpret_cast<void(CC_THISCALL *)(void *)>(kDestructStepAddress)(this);
    if (queue != nullptr)
    {
        void **queueVtable = *reinterpret_cast<void ***>(queue);
        reinterpret_cast<void(CC_THISCALL *)(void *, uint8_t)>(queueVtable[0])(queue, 3);
        queue = nullptr;
    }
    if (soundCards != nullptr)
    {
        reinterpret_cast<void(CC_THISCALL *)(void *, uint8_t)>(kSoundCardArrayDeleteAddress)(soundCards, 3);
        soundCards = nullptr;
    }
}

/* 0x190016B6 (thiscall, one argument: flags, ret 4; returns this): the scalar deleting destructor. The object is freed when bit 0 of
 * the flags is set. */
SoundEngineCore *SoundEngineCore::DeletingDestruct(uint8_t flags)
{
    Destruct();
    if ((flags & 1) != 0)
        FreeBlock(this);
    return this;
}

CC_THISCALL void S4R_SoundEngineCore_Destruct(SoundEngineCore *self) { self->Destruct(); }
CC_THISCALL SoundEngineCore *S4R_SoundEngineCore_DeletingDestruct(SoundEngineCore *self, uint8_t flags)
{
    return self->DeletingDestruct(flags);
}

} // namespace engine::soundengine

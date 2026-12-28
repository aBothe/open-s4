/*
 * SoundEngineCore_SampleSlots.cpp - the sample slot helper of SoundEngineCore (the part of SoundEngineCore.cpp that handles the
 * sample slot array). Names are guesses from the listing. The S4R_ function at the bottom is the hook entry point.
 */
#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "SoundEngineCore.hpp"

namespace engine::soundengine {

/* 0x190027D7 (thiscall, one argument: the handle, ret 4): walks the sample slots (sampleSlotCount entries at samples); a slot whose
 * handle is the argument gets id 0, which marks it free. */
void SoundEngineCore::ClearSampleHandle(uint32_t handle)
{
    for (int32_t index = 0; index < sampleSlotCount; ++index)
    {
        SoundSlot &slot = samples[index];
        if (reinterpret_cast<uintptr_t>(slot.handle) == handle)
            slot.id = 0;
    }
}

CC_THISCALL void S4R_SoundEngineCore_ClearSampleHandle(SoundEngineCore *self, uint32_t handle)
{
    self->ClearSampleHandle(handle);
}

} // namespace engine::soundengine

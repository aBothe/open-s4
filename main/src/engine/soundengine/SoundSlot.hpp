/*
 * SoundSlot.hpp - one sample or stream slot of the SoundEngine.dll engine object (SoundEngineCore). 16 bytes.
 * Samples (array at SoundEngineCore +0x28) and streams (array at +0x2C) share the layout; +0xC differs (see the union).
 * Layout recovered from the listing of 0x1900165A, 0x190017FB, 0x19001ACF, 0x190019C6 (names after their use).
 */
#ifndef S4R_SOUNDENGINE_SOUNDSLOT_HPP
#define S4R_SOUNDENGINE_SOUNDSLOT_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::soundengine {

struct SoundSlot {
    int32_t id;          /* +0x0: the play id of the slot (from SoundEngineCore::nextHandleId); -1 when new, 0 when free */
    int16_t volume;      /* +0x4: last volume set (word) */
    int16_t pan;         /* +0x6: last pan set (word; samples only) */
    void *handle;        /* +0x8: AIL sample or stream handle */
    union {
        void *lockedBuffer;   /* +0xC (samples): memory block locked for the sample data */
        struct {
            uint8_t streamActive; /* +0xC (streams): 1 while the stream is in use, cleared when it ends */
            uint8_t streamPad;    /* +0xD */
            int16_t queueSlot;    /* +0xE (streams): index of the playlist queue entry that started it, -1 when none */
        };
    };
};

static_assert(sizeof(SoundSlot) == 0x10, "SoundSlot is 16 bytes");
static_assert(offsetof(SoundSlot, id) == 0x0, "id");
static_assert(offsetof(SoundSlot, volume) == 0x4, "volume");
static_assert(offsetof(SoundSlot, pan) == 0x6, "pan");
static_assert(offsetof(SoundSlot, handle) == 0x8, "handle");
static_assert(offsetof(SoundSlot, lockedBuffer) == 0xC, "lockedBuffer");
static_assert(offsetof(SoundSlot, queueSlot) == 0xE, "queueSlot");

} // namespace engine::soundengine

#endif

/*
 * SoundCardInfo.hpp - one sound card entry of SoundEngineCore (array at +0x34, 20 bytes per entry). Only the first dword
 * (the device number handed to AIL_waveOutOpen) is read by the code ported so far (OpenDriver, 0x19001933).
 */
#ifndef S4R_SOUNDENGINE_SOUNDCARDINFO_HPP
#define S4R_SOUNDENGINE_SOUNDCARDINFO_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::soundengine {

struct SoundCardInfo {
    int32_t deviceId; /* +0x0: device number for AIL_waveOutOpen */
    uint8_t rest[16]; /* +0x4..+0x13: not read by the code ported so far */
};

static_assert(sizeof(SoundCardInfo) == 20, "SoundCardInfo is 20 bytes");
static_assert(offsetof(SoundCardInfo, deviceId) == 0x0, "deviceId");

} // namespace engine::soundengine

#endif

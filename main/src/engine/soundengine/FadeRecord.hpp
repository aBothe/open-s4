/*
 * FadeRecord.hpp - one volume fade of SoundEngineCore (allocated by 0x19001E8E with operator new(0x20)). Guess: names from
 * the uses in 0x19001E8E (Fade) and 0x19001FA3 (UpdateFades), ported as SoundEngineCore::Fade and ::UpdateFades (x87 parts in asm).
 */
#ifndef S4R_SOUNDENGINE_FADERECORD_HPP
#define S4R_SOUNDENGINE_FADERECORD_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine::soundengine {

struct FadeRecord {
    int32_t id;        /* +0x0: the play id (handle) that is faded */
    int32_t reserved4; /* +0x4: not used by the code seen */
    double value;      /* +0x8: current volume, advanced by step every timer tick */
    double target;     /* +0x10: the volume the fade ends at */
    double step;       /* +0x18: volume change per tick */
};

static_assert(sizeof(FadeRecord) == 0x20, "FadeRecord is 0x20 bytes");
static_assert(offsetof(FadeRecord, id) == 0x0, "id");
static_assert(offsetof(FadeRecord, value) == 0x8, "value");
static_assert(offsetof(FadeRecord, target) == 0x10, "target");
static_assert(offsetof(FadeRecord, step) == 0x18, "step");

} // namespace engine::soundengine

#endif

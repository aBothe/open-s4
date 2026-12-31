/* game/FogMask.hpp - FogMask */
#pragma once


namespace game::map {

/* The bit masks of a fog byte. */
enum FogMask {
    FogMaskPrimary = 0x07,   /* bits 0-2 */
    FogMaskSecondary = 0x38, /* bits 3-5 */
    FogMaskKept = 0xC0,      /* bits 6-7, kept by the writers */
};

} /* namespace game::map */

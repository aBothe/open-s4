/* game/FogMask.hpp - FogMask */
#ifndef S4R_GAME_FOGMASK_HPP
#define S4R_GAME_FOGMASK_HPP

#include "msvc6.h"

namespace game::map {

/* The bit masks of a fog byte. */
enum FogMask {
    FogMaskPrimary = 0x07,   /* bits 0-2 */
    FogMaskSecondary = 0x38, /* bits 3-5 */
    FogMaskKept = 0xC0,      /* bits 6-7, kept by the writers */
};

} /* namespace game::map */

#endif

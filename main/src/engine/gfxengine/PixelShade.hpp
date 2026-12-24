/*
 * PixelShade.hpp - scales one row of 256 16-bit pixels by a factor (GfxEngine.dll 0x18C22F30).
 *
 * GUESS: the class name, from its job (the original has no name for it).
 */
#ifndef S4R_ENGINE_GFXENGINE_PIXELSHADE_HPP
#define S4R_ENGINE_GFXENGINE_PIXELSHADE_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine {

class PixelShade {
public:
    /* 0x18C22F30 (cdecl, two stack arguments, no result: the callers overwrite eax). The row of 256 pixels at *source is
     * scaled by factor into the 512-byte buffer at 0x18C7591C, and *source is set to that buffer. factor <= 0 fills the
     * buffer with 0xFFFFFFFF; factor above 0xE6 changes nothing. The colour format is the one of 0x18C39024 (2 = 565,
     * otherwise 555); each component is multiplied by factor in 16 bits, then shifted back. */
    static void Scale(uint16_t **source, int32_t factor);
};

} // namespace engine::gfxengine

#endif

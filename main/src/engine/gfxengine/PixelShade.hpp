/*
 * PixelShade.hpp - scales one row of 256 16-bit pixels by a factor (GfxEngine.dll 0x18C22F30).
 *
 * GUESS: the class name, from its job (the original has no name for it).
 */
#ifndef S4R_ENGINE_GFXENGINE_PIXELSHADE_HPP
#define S4R_ENGINE_GFXENGINE_PIXELSHADE_HPP

#include <stdint.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

class PixelShade {
public:
    /* 0x18C22F30 (cdecl, two stack arguments, no result: the callers overwrite eax). The row of 256 pixels at *source is
     * scaled by factor into the 512-byte buffer at 0x18C7591C, and *source is set to that buffer. factor <= 0 fills the
     * buffer with 0xFFFFFFFF; factor above 0xE6 changes nothing. The colour format is the one of 0x18C39024 (2 = 565,
     * otherwise 555); each component is multiplied by factor in 16 bits, then shifted back. */
    static void Scale(uint16_t **source, int32_t factor);

    /* the scratch dwords Scale writes (the names are GUESSES from their use): the source, the target and the factor of
     * the 565 path (0x18C7671C, 0x18C76730, 0x18C74A3C) and of the other formats (0x18C74C58, 0x18C76314, 0x18C74238) */
    static uint32_t &Source565() { return GAME_VAR(uint32_t, GFX_ADDR(S4R_surfaceState)); }
    static uint32_t &Target565() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0x14)); }
    static uint32_t &Factor565() { return GAME_VAR(uint32_t, GFX_ADDR(S4R_factor565)); }
    static uint32_t &Source555() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_drawScratch) + 0x18)); }
    static uint32_t &Target555() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_drawState) + 0x10)); }
    static uint32_t &Factor555() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_objectCounts) + 0x8)); }
};

} // namespace engine::gfxengine

#endif

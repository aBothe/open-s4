/* GfxRenderConfiguration.hpp - the 40-byte configuration that GfxEngine.dll's IGfxEngine::RebuildRenderEnvironment takes by value
 * (its mangled name ends in "USGfxRenderConfiguration"). The global at 0x456F00 holds it. 0x417AE0 (UpdateRenderEnvironment) sets
 * the members from firstArgument to screenOriginY; the first three and the last two dwords are not written there and their
 * meaning is not known yet. The member names are guesses from how 0x417AE0 uses them. */
#ifndef S4E_GFX_GFXRENDERCONFIGURATION_HPP
#define S4E_GFX_GFXRENDERCONFIGURATION_HPP

#include <stdint.h>

namespace editor {
namespace gfx {

struct GfxRenderConfiguration {
    int32_t unknownFirst;   /* 0x456F00, not written by 0x417AE0 */
    int32_t unknownSecond;  /* 0x456F04, not written by 0x417AE0 */
    int32_t unknownThird;   /* 0x456F08, not written by 0x417AE0 */
    int32_t firstArgument;  /* 0x456F0C: first argument of 0x417AE0 (guess) */
    int32_t secondArgument; /* 0x456F10: second argument of 0x417AE0 (guess) */
    int32_t thirdArgument;  /* 0x456F14: third argument of 0x417AE0, above 1 (guess) */
    int32_t screenOriginX;  /* 0x456F18: x of the client origin in screen coordinates (ClientToScreen) */
    int32_t screenOriginY;  /* 0x456F1C: y of the client origin in screen coordinates (ClientToScreen) */
    int32_t unknownEighth;  /* 0x456F20, not written by 0x417AE0 */
    int32_t unknownNinth;   /* 0x456F24, not written by 0x417AE0 */
};

static_assert(sizeof(GfxRenderConfiguration) == 40, "GfxRenderConfiguration is 40 bytes: ten dwords copied by 0x417AE0");

} // namespace gfx
} // namespace editor

#endif

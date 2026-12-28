/*
 * GfxPixelState.hpp - GfxPixelState: the globals that depend on the pixel format of the primary surface.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXPIXELSTATE_HPP
#define S4R_ENGINE_GFXENGINE_GFXPIXELSTATE_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxPixelState {
    /* the colour class: 1 or 2, from the primary surface's pixel format (IGfxEngine::GetGfxMode) */
    static uint32_t &ColourClass() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_viewState) + 0x34)); }
    static uint32_t IsClassOne() { return ColourClass() == 1 ? 1u : 0u; }
    /* the colour key pair of the cursors, by colour class: the key of class 1 (+0x8) and the key of the other classes (+0x10) */
    static uint32_t &ClassOneColourKey() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_cursorKeys) + 0x8)); }
    static uint32_t &OtherClassColourKey() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_cursorKeys) + 0x10)); }
    static uint32_t CursorKey() { return ColourClass() == 1 ? ClassOneColourKey() : OtherClassColourKey(); }
    static void *CursorKeyAddress() { return ColourClass() == 1 ? static_cast<void *>(&ClassOneColourKey()) : static_cast<void *>(&OtherClassColourKey()); }
    static void *MiniMapKeyAddress() { return (void *)(GFX_ADDR(S4R_cursorSettings) + 0x18); }               /* the colour key of the minimap surfaces */
};

} // namespace engine::gfxengine

#endif

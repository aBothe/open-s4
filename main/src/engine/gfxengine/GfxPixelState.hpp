/*
 * GfxPixelState.hpp - GfxPixelState: the globals that depend on the pixel format of the primary surface.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXPIXELSTATE_HPP
#define S4R_ENGINE_GFXENGINE_GFXPIXELSTATE_HPP

#include "msvc6.h"

namespace engine::gfxengine {

struct GfxPixelState {
    /* the colour class: 1 or 2, from the primary surface's pixel format (IGfxEngine::GetGfxMode) */
    static uint32_t &ColourClass() { return GAME_VAR(uint32_t, 0x18C39024); }
    static uint32_t IsClassOne() { return ColourClass() == 1 ? 1u : 0u; }
    /* the colour key pair of the cursors, by colour class: the value and its address */
    static uint32_t CursorKey() { return ColourClass() == 1 ? GAME_VAR(uint32_t, 0x18C38FB0) : GAME_VAR(uint32_t, 0x18C38FB8); }
    static void *CursorKeyAddress() { return ColourClass() == 1 ? (void *)0x18C38FB0 : (void *)0x18C38FB8; }
    static void *MiniMapKeyAddress() { return (void *)0x18C665B8; }               /* the colour key of the minimap surfaces */
    static uint8_t &Unknown39078() { return GAME_VAR(uint8_t, 0x18C39078); }      /* set to 1 by the common init */
};

} // namespace engine::gfxengine

#endif

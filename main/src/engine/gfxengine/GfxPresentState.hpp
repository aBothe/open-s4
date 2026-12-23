/*
 * GfxPresentState.hpp - GfxPresentState: the globals of the frame blit to the primary surface (GfxFramePresenter).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXPRESENTSTATE_HPP
#define S4R_ENGINE_GFXENGINE_GFXPRESENTSTATE_HPP

#include "msvc6.h"

namespace engine::gfxengine {

struct GfxPresentState {
    /* the minimap is blitted too when nonzero (name from that use; its writers are not rebuilt) */
    static uint8_t &MiniMapVisible() { return GAME_VAR(uint8_t, 0x18C3906D); }
    /* the minimap's destination rectangle on the screen (written by 0x18C04F50: the origin plus 240 x 160) */
    static RECT &MiniMapDestination() { return GAME_VAR(RECT, 0x18C40940); }
    /* the rectangle of the minimap surface; only its extent is used */
    static RECT &MiniMapSource() { return GAME_VAR(RECT, 0x18C386F0); }
    /* the DDBLTFX of the frame blits */
    static void *BltFx() { return (void *)0x18C66490; }
};

} // namespace engine::gfxengine

#endif

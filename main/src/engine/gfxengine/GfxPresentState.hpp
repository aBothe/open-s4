/*
 * GfxPresentState.hpp - GfxPresentState: the globals of the frame blit to the primary surface (GfxFramePresenter).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXPRESENTSTATE_HPP
#define S4R_ENGINE_GFXENGINE_GFXPRESENTSTATE_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxPresentState {
    /* the minimap's destination rectangle is MiniMapPlacement::ScreenRect(); the minimap is blitted too when
     * GfxFrameState::MiniMapOn() is nonzero (0x18C3906D) */
    /* the rectangle of the minimap surface; only its extent is used */
    static RECT &MiniMapSource() { static RECT value = {0, 0, 240, 160}; return value; }   /* 0x18C386F0 */
    /* the DDBLTFX of the frame blits */
    static void *BltFx() { return (void *)(GFX_ADDR(S4R_objectRecords) + 0x5C4); }
};

} // namespace engine::gfxengine

#endif

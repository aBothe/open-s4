/*
 * GfxFrameState.hpp - the per-frame flags of RenderFrame (0x18C055C0); the names come from their use there. The
 * full-redraw flag (0x18C3906B) is LayerFullRedraw() of GfxEngineGlobals.hpp.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXFRAMESTATE_HPP
#define S4R_ENGINE_GFXENGINE_GFXFRAMESTATE_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxFrameState {
    static uint32_t &ReinitCountdown() { static uint32_t value = {}; return value; } /* frames skipped after a reinit */
    static uint8_t &WasMinimized()     { static uint8_t value = {}; return value; }
    static uint8_t &ViewChanged()      { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x7A)); }
    /* the delta flag (0x18C3906C) is DeltaRows::Changed() and the row range (0x18C39080, 0x18C39084) DeltaRows::Min/Max() */
    static uint8_t &MiniMapOn()        { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x7D)); }
    static uint8_t &Scrolled()         { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x7E)); }
    static uint8_t &CameraScrolled()   { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x7F)); }
    static uint8_t &MiniMapRefresh()   { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_viewState) + 0x88)); }
};

} /* namespace engine::gfxengine */

#endif

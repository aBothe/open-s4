/*
 * GfxFrameState.hpp - the per-frame flags of RenderFrame (0x18C055C0); the names come from their use there. The
 * full-redraw flag (0x18C3906B) is LayerFullRedraw() of GfxEngineGlobals.hpp.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXFRAMESTATE_HPP
#define S4R_ENGINE_GFXENGINE_GFXFRAMESTATE_HPP

#include "msvc6.h"

namespace engine::gfxengine {

struct GfxFrameState {
    static uint32_t &ReinitCountdown() { return GAME_VAR(uint32_t, 0x18C40A5C); } /* frames skipped after a reinit */
    static uint8_t &WasMinimized()     { return GAME_VAR(uint8_t, 0x18C40A60); }
    static uint8_t &ViewChanged()      { return GAME_VAR(uint8_t, 0x18C3906A); }
    static uint8_t &DeltaChanged()     { return GAME_VAR(uint8_t, 0x18C3906C); }
    static uint8_t &MiniMapOn()        { return GAME_VAR(uint8_t, 0x18C3906D); }
    static uint8_t &Scrolled()         { return GAME_VAR(uint8_t, 0x18C3906E); }
    static uint8_t &CameraScrolled()   { return GAME_VAR(uint8_t, 0x18C3906F); }
    static uint8_t &MiniMapRefresh()   { return GAME_VAR(uint8_t, 0x18C39078); }
    /* the rows of the delta draw */
    static int32_t &RowMin()           { return GAME_VAR(int32_t, 0x18C39080); }
    static int32_t &RowMax()           { return GAME_VAR(int32_t, 0x18C39084); }
};

} /* namespace engine::gfxengine */

#endif

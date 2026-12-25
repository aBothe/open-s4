/*
 * MiniMapPlacement.hpp - where IGfxEngine::EnableMiniMap puts the mini map (the switch is GfxFrameState::MiniMapOn).
 */
#ifndef S4R_ENGINE_GFXENGINE_MINIMAPPLACEMENT_HPP
#define S4R_ENGINE_GFXENGINE_MINIMAPPLACEMENT_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

class MiniMapPlacement {
public:
    static constexpr int32_t kWidth = 0xF0;
    static constexpr int32_t kHeight = 0xA0;

    struct Origin { int32_t x, y; };            /* the arguments a, b */

    static Origin &Position() { return GAME_VAR(Origin, (GFX_ADDR(S4R_viewState) + 0x80)); }
    static HWND &Window() { return GAME_VAR(HWND, (GFX_ADDR(S4R_viewState) + 0x60)); }   /* also the clipper's window */
    static RECT &ScreenRect() { static RECT value = {}; return value; } /* (a, b) to (a + 0xF0, b + 0xA0) */

    /* 0x18C04F50 (cdecl, no arguments): stores ScreenRect from Position(); returns the right edge (eax of the original) */
    static int32_t UpdateScreenRect();
};
static_assert(sizeof(MiniMapPlacement::Origin) == 8, "MiniMapPlacement::Origin");

/* hook entry of 0x18C04F50 (no arguments, the caller takes nothing back, so cdecl and stdcall are the same) */
int32_t CC_CDECL S4R_MiniMapPlacement_UpdateScreenRect();

} /* namespace engine::gfxengine */

#endif

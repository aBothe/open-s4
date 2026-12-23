/*
 * MiniMapPlacement.hpp - where IGfxEngine::EnableMiniMap puts the mini map (the switch is GfxFrameState::MiniMapOn).
 */
#ifndef S4R_ENGINE_GFXENGINE_MINIMAPPLACEMENT_HPP
#define S4R_ENGINE_GFXENGINE_MINIMAPPLACEMENT_HPP

#include "msvc6.h"

namespace engine::gfxengine {

class MiniMapPlacement {
public:
    static constexpr int32_t kWidth = 0xF0;
    static constexpr int32_t kHeight = 0xA0;

    struct Origin { int32_t x, y; };            /* the arguments a, b */

    static Origin &Position() { return GAME_VAR(Origin, 0x18C39070); }
    static HWND &Window() { return GAME_VAR(HWND, 0x18C39050); }   /* also the clipper's window */
    static RECT &ScreenRect() { return GAME_VAR(RECT, 0x18C40940); } /* (a, b) to (a + 0xF0, b + 0xA0) */
};
static_assert(sizeof(MiniMapPlacement::Origin) == 8, "MiniMapPlacement::Origin");

} /* namespace engine::gfxengine */

#endif

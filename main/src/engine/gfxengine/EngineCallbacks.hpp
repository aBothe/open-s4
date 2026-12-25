/*
 * EngineCallbacks.hpp - the globals of GfxEngine.dll that keep the game's callbacks.
 */
#ifndef S4R_ENGINE_GFXENGINE_ENGINECALLBACKS_HPP
#define S4R_ENGINE_GFXENGINE_ENGINECALLBACKS_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/IGfxEngine.hpp"

namespace engine::gfxengine {

struct EngineCallbacks {
    static GfxIconSelectProc &IconSelect() { return GAME_VAR(GfxIconSelectProc, 0x18C76760); }
    static GfxIconGetProc &IconGet() { return GAME_VAR(GfxIconGetProc, 0x18C76764); }
    static GfxReloadProc &Reload() { return GAME_VAR(GfxReloadProc, (GFX_ADDR(S4R_cursorSettings) + 0x20)); }
    static GfxOwnerIdProc &OwnerId() { return GAME_VAR(GfxOwnerIdProc, 0x18C76768); }
    static GfxMiniMapColorProc &MiniMapColor() { return GAME_VAR(GfxMiniMapColorProc, GFX_ADDR(S4R_miniMapColorProc)); }
};

} // namespace engine::gfxengine

#endif

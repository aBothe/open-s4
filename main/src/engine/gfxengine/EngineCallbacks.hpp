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
    static GfxIconSelectProc &IconSelect() { return GAME_VAR(GfxIconSelectProc, (GFX_ADDR(S4R_engineCallbacks) + 0x24)); }
    static GfxIconGetProc &IconGet() { return GAME_VAR(GfxIconGetProc, (GFX_ADDR(S4R_engineCallbacks) + 0x28)); }
    static GfxReloadProc &Reload() { return GAME_VAR(GfxReloadProc, (GFX_ADDR(S4R_cursorSettings) + 0x20)); }
    static GfxOwnerIdProc &OwnerId() { return GAME_VAR(GfxOwnerIdProc, (GFX_ADDR(S4R_engineCallbacks) + 0x2C)); }
    static GfxMiniMapColorProc &MiniMapColor() { return GAME_VAR(GfxMiniMapColorProc, GFX_ADDR(S4R_miniMapColorProc)); }
};

} // namespace engine::gfxengine

#endif

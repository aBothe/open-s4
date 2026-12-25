/* ExportGlobals.hpp - the single globals behind the small setters and getters of IGfxEngine */
#ifndef S4R_ENGINE_GFXENGINE_EXPORTGLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_EXPORTGLOBALS_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/IGfxEngine.hpp"

namespace engine::gfxengine {

struct ExportGlobals {
    /* set by RebuildRenderEnvironment, returned by Use4444Palettes */
    /* 0x18C39060 (the zoom factor) is CameraViewState::TriangleScale(), and 0x18C3906A (set by the layer and size
     * setters) is GfxFrameState::ViewChanged() */
    static void *&EffectSystem() { return GAME_VAR(void *, (GFX_ADDR(S4R_engineCallbacks) + 0x30)); }
    static GfxObjectInfoProc &ObjectInfoProc() { return GAME_VAR(GfxObjectInfoProc, (GFX_ADDR(S4R_engineCallbacks) + 0x20)); }
};

} /* namespace engine::gfxengine */

#endif

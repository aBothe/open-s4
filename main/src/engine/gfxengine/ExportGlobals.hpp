/* ExportGlobals.hpp - the single globals behind the small setters and getters of IGfxEngine */
#ifndef S4R_ENGINE_GFXENGINE_EXPORTGLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_EXPORTGLOBALS_HPP

#include "msvc6.h"
#include "engine/IGfxEngine.hpp"

namespace engine::gfxengine {

struct ExportGlobals {
    /* set by RebuildRenderEnvironment, returned by Use4444Palettes */
    static uint8_t &HardwareObjectRendering() { return GAME_VAR(uint8_t, 0x18C3907A); }
    /* 0x18C39060 (the zoom factor) is CameraViewState::TriangleScale(), and 0x18C3906A (set by the layer and size
     * setters) is GfxFrameState::ViewChanged() */
    static void *&EffectSystem() { return GAME_VAR(void *, 0x18C7676C); }
    static GfxObjectInfoProc &ObjectInfoProc() { return GAME_VAR(GfxObjectInfoProc, 0x18C7675C); }
};

} /* namespace engine::gfxengine */

#endif

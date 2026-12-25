/*
 * VideoMode.hpp - what EnableVideoMode of GfxEngine.dll works on: the saved render configuration and the video surface
 * slots (helpers of the original, called at their addresses).
 */
#ifndef S4R_ENGINE_GFXENGINE_VIDEOMODE_HPP
#define S4R_ENGINE_GFXENGINE_VIDEOMODE_HPP

#include <stddef.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"

namespace engine::gfxengine {

class VideoMode {
public:
    /* the descriptor of a video surface slot */
    struct SurfaceDesc {
        int32_t x;
        int32_t y;
        int32_t width;
        int32_t height;
        uint8_t flag;
    };
    static_assert(offsetof(SurfaceDesc, flag) == 0x10, "VideoMode::SurfaceDesc::flag");
    static_assert(sizeof(SurfaceDesc) == 0x14, "VideoMode::SurfaceDesc size");

    /* the configuration saved while the video mode is on (0x18C40900) */
    static engine::SGfxRenderConfiguration &SavedConfig()
    { return GAME_VAR(engine::SGfxRenderConfiguration, GFX_ADDR(S4R_videoConfig)); }

    /* 0x18C08270, stdcall, ret 8: releases the surface slot 'index' of the device (result not used here) */
    static void ReleaseSlot(IGfxEngine *self, int index)
    { RebuiltGfxEngine::From(self)->DestroyGuiSurface(index); }
    /* 0x18C080B0, stdcall, ret 0xC: creates the video surface of slot 'index'; -1 is the failure value.
     * Kept at its address: the desc is a VideoMode::SurfaceDesc, while the rebuilt CreateGuiSurface takes a
     * GfxGuiSurfaceDescription. */
    static int32_t CreateSlot(IGfxEngine *self, int index, const SurfaceDesc *desc)
    { return ((int32_t(CC_STDCALL *)(IGfxEngine *, int, const SurfaceDesc *))0x18C080B0)(self, index, desc); }
    /* 0x18C08430, stdcall, ret 0xC: makes the slot 'index' the active one (result not used here) */
    static void ActivateSlot(IGfxEngine *self, int index, bool active)
    { RebuiltGfxEngine::From(self)->SetVisibilityOfGuiSurface(index, static_cast<uint8_t>(active)); }
};

} /* namespace engine::gfxengine */

#endif

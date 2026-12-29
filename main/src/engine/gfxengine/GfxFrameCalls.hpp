/*
 * GfxFrameCalls.hpp - the original functions of GfxEngine.dll that the frame draw calls at their addresses (not rebuilt
 * here, or hooked elsewhere).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXFRAMECALLS_HPP
#define S4R_ENGINE_GFXENGINE_GFXFRAMECALLS_HPP

#include "engine/gfxengine/drawobjects/DrawObjects.hpp"
#include "engine/WinApi.hpp"
#include <stdint.h>
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/GfxCursor.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/MiniMap.hpp"
#include "engine/gfxengine/MiniMapRenderer.hpp"
#include "engine/gfxengine/landscape/Draw.hpp"
#include "engine/gfxengine/delta/DeltaBody.hpp"
#include "engine/gfxengine/camera/CameraDraw.hpp"

namespace engine::gfxengine {

struct GfxFrameCalls {
    static bool SetupRenderObject(IGfxEngine *self)                  /* 0x18C0F5F0 (rebuilt: InitRenderObject) */
    { return RebuiltGfxEngine::From(self)->InitRenderObject(); }
    static uint8_t DrawLandscapeFull(uint32_t x, uint32_t y)         /* 0x18C230F0 (rebuilt: landscape::Draw) */
    { return landscape::Draw::Run(x, y); }
    static uint8_t DrawLandscapeDelta(uint32_t x, uint32_t y)        /* 0x18C25610 (rebuilt: delta::DeltaBody) */
    { return delta::DeltaBody::Draw(x, y); }
    static uint8_t DrawCameraLandscape(uint32_t x, uint32_t y)       /* 0x18C2C240 (rebuilt: camera::CameraDraw) */
    { return camera::CameraDraw::Run(x, y); }
    static void DrawObjects(uint32_t cameraView)                     /* 0x18C11BB0, cdecl (0 main view, 1 camera) */
    { drawobjects::DrawObjects::Run(cameraView); }
    static void MiniMapStep10EC0() { MiniMapRenderer::Redraw(); }
    static void MiniMapStep11720() { MiniMap::DrawViewFrame(); }
    static void MiniMapStep10C90() { MiniMapRenderer::RefreshObjectsStep(); }
    static void MiniMapStep10920() { MiniMapRenderer::RefreshTerrainStep(); }
    static void MiniMapStep11B10() { MiniMapRenderer::AdvanceScanPhase(); }
    static uint32_t BlitCursor(void *cursor, GfxSurface *target)     /* 0x18C104E0 (rebuilt: GfxCursor::Blit) */
    { return static_cast<GfxCursor *>(cursor)->Blit(target); }
    static uint32_t TickCount() { return engine::winapi::kernel32::GetTickCount(); }
};

} /* namespace engine::gfxengine */

#endif

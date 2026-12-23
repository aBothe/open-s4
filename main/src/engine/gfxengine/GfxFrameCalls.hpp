/*
 * GfxFrameCalls.hpp - the original functions of GfxEngine.dll that the frame draw calls at their addresses (not rebuilt
 * here, or hooked elsewhere).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXFRAMECALLS_HPP
#define S4R_ENGINE_GFXENGINE_GFXFRAMECALLS_HPP

#include "msvc6.h"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/GfxSurface.hpp"

namespace engine::gfxengine {

struct GfxFrameCalls {
    static bool SetupRenderObject(IGfxEngine *self)                  /* 0x18C0F5F0, cdecl */
    { return ((bool(CC_CDECL *)(IGfxEngine *))0x18C0F5F0)(self); }
    static uint8_t DrawLandscapeFull(uint32_t x, uint32_t y)         /* 0x18C230F0, cdecl */
    { return ((uint8_t(CC_CDECL *)(uint32_t, uint32_t))0x18C230F0)(x, y); }
    static uint8_t DrawLandscapeDelta(uint32_t x, uint32_t y)        /* 0x18C25610, cdecl */
    { return ((uint8_t(CC_CDECL *)(uint32_t, uint32_t))0x18C25610)(x, y); }
    static uint8_t DrawCameraLandscape(uint32_t x, uint32_t y)       /* 0x18C2C240, cdecl */
    { return ((uint8_t(CC_CDECL *)(uint32_t, uint32_t))0x18C2C240)(x, y); }
    static void DrawObjects(uint32_t cameraView)                     /* 0x18C11BB0, cdecl (0 main view, 1 camera) */
    { ((void(CC_CDECL *)(uint32_t))0x18C11BB0)(cameraView); }
    static void MiniMapStep10EC0() { ((void(CC_CDECL *)())0x18C10EC0)(); }
    static void MiniMapStep11720() { ((void(CC_CDECL *)())0x18C11720)(); }
    static void MiniMapStep10C90() { ((void(CC_CDECL *)())0x18C10C90)(); }
    static void MiniMapStep10920() { ((void(CC_CDECL *)())0x18C10920)(); }
    static void MiniMapStep11B10() { ((void(CC_CDECL *)())0x18C11B10)(); }
    static uint32_t BlitCursor(void *cursor, GfxSurface *target)     /* 0x18C104E0, thiscall, ret 4 */
    { return ((uint32_t(CC_THISCALL *)(void *, GfxSurface *))0x18C104E0)(cursor, target); }
    static uint32_t TickCount() { return ((uint32_t(CC_STDCALL *)())IAT_PTR(0x18C31040))(); } /* GetTickCount */
};

} /* namespace engine::gfxengine */

#endif

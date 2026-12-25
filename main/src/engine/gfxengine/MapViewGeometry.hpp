/*
 * MapViewGeometry.hpp - the globals of GfxEngine.dll (image base 0x18C00000) that place the map on the screen, as read
 * by the map and screen coordinate functions. The names follow RebuiltGfxEngine_Camera.cpp, which writes most of them.
 */
#ifndef S4R_ENGINE_GFXENGINE_MAPVIEWGEOMETRY_HPP
#define S4R_ENGINE_GFXENGINE_MAPVIEWGEOMETRY_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include "s4.h"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

/* 0x18C3A508: float(view width), 24 at start; a C symbol because drawobjects/Math.hpp reads it in inline asm */
extern "C" float S4R_viewWidthFloat;

namespace engine::gfxengine {

struct MapViewGeometry {
    static int32_t &ViewWidth() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x8)); }          /* the triangle width, 16.16 */
    static int32_t &ViewHeight() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0xC)); }         /* the view height, 16.16 */
    static int32_t &ScrollX() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x24)); }            /* scroll quotient and fraction */
    static int32_t &ScrollY() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x28)); }
    static int32_t &ScrollFracX() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x2C)); }
    static int32_t &ScrollFracY() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x30)); }
    static int32_t &LeftGuiBorderWidth() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x38)); } /* SetWidthOfLeftGuiBorder */
    static int32_t &CameraMode() { static int32_t value = 1; return value; }         /* SetCameraMode */
    static const float &ScaleBase() { return constants::kViewScaleBase; }  /* a float constant of the view scale, read by the screen scale code (GUESS) */
    static float &ViewWidthFloat() { return S4R_viewWidthFloat; }         /* float(view width) */
    /* 0x18C333F0: the factor 1.65 (GUESS: the name is from the comment of its uses) */
    static const float &ScreenScaleFactor() { return constants::kScale165; }
    /* 1.65 * [0x18C31138] as an integer, written by 0x18C068D0 */
    static int32_t &CellScreenScale() { static int32_t value = {}; return value; }
    static int32_t RenderWidth() { return static_cast<int32_t>(RenderConfig().width); }   /* 0x18C38FD8 */
    static int32_t RenderHeight() { return static_cast<int32_t>(RenderConfig().height); } /* 0x18C38FDC */

    /* 0x18C068D0 (cdecl, no arguments): CellScreenScale = int(1.65 * [0x18C31138]); returns the low dword (eax of the
     * original) */
    static uint32_t UpdateCellScreenScale();
};

/* hook entry of 0x18C068D0 (no arguments) */
uint32_t CC_CDECL S4R_MapViewGeometry_UpdateCellScreenScale();

} /* namespace engine::gfxengine */

#endif

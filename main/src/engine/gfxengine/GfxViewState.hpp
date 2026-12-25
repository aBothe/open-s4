/*
 * GfxViewState.hpp - the globals that describe the view being drawn, and the swap between the main view and the camera
 * window (0x18C05420). The draws read only the "current" set; Swap exchanges it with the camera's set.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXVIEWSTATE_HPP
#define S4R_ENGINE_GFXENGINE_GFXVIEWSTATE_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine {

class GfxViewState {
public:
    /* 0x18C05420: cdecl, one argument of which only the low byte is read (nonzero: to the camera view; 0: back) */
    static void Swap(uint32_t toCamera);

    /* the screen position of the view being drawn */
    static int32_t &OriginX() { return GAME_VAR(int32_t, GFX_ADDR(S4R_viewState)); }
    static int32_t &OriginY() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x4)); }

    /* SetWidthOfLeftGuiBorder writes the main value; the camera's counterpart is at +4 */
    static uint32_t &LeftBorder()       { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_viewState) + 0x38)); }
    static uint32_t &CameraLeftBorder() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_viewState) + 0x3C)); }

    /* floats, only moved here, so kept as dwords: SetTriangleSize / SetCameraTriangleSize write them */
    static uint32_t &TriangleScaleBits()       { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_viewState) + 0x70)); }
    static uint32_t &CameraTriangleScaleBits() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_viewState) + 0x74)); }
    /* floats as dwords: float(view size) of each view; the draws multiply heights by the current one */
    static uint32_t &HeightScaleBits()       { return reinterpret_cast<uint32_t &>(S4R_viewWidthFloat); }
    static uint32_t &CameraHeightScaleBits() { return reinterpret_cast<uint32_t &>(CameraViewState::CameraWidthFloat()); }

    /* 0x18C76318: points to "view width / 24" of the current view (0x18C3A028 main, 0x18C3A02C camera) */
    static uint32_t &TwentyFourthPointer() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_drawState) + 0x14)); }

    /* 0x18C76738: a table pointer (0x18C74C5C main, 0x18C7423C camera); what the tables hold is not known */
    static uint32_t &Table76738() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0x1C)); }

    /* 0x18C408F4 and 0x18C408F8: the pair that SetPair408F4 stores (their use is not known; named after their addresses) */
    static int32_t &Pair408F4X() { return GAME_VAR(int32_t, GFX_ADDR(S4R_pair408F4)); }
    static int32_t &Pair408F8Y() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_pair408F4) + 0x4)); }

    /* 0x18C03310 (cdecl, x, y): stores the pair at 0x18C408F4 and 0x18C408F8 (their use is not known); returns x,
     * which the original leaves in eax */
    static int32_t SetPair408F4(int32_t x, int32_t y)
    {
        Pair408F4X() = x;
        Pair408F8Y() = y;
        return x;
    }
};

/* hook entry of GfxViewState::SetPair408F4 (0x18C03310, cdecl, ret 0) */
int32_t CC_CDECL S4R_GfxViewState_SetPair408F4(int32_t x, int32_t y);

} /* namespace engine::gfxengine */

#endif

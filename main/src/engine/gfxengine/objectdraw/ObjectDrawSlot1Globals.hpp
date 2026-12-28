/*
 * ObjectDrawSlot1Globals.hpp - the GfxEngine.dll globals that the object draw 0x18C1D060 reads. The names are GUESSES
 * from their use; the address is in each comment.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT1GLOBALS_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWSLOT1GLOBALS_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

struct ObjectDrawSlot1Globals {
    /* 0x18C38FD8: the first column behind the clip rectangle (a draw starting there or further right is skipped) */
    static int32_t &ClipRight() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x10)); }
    /* 0x18C38FDC: the first row behind the clip rectangle */
    static int32_t &ClipBottom() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_renderConfig) + 0x14)); }
    /* 0x18C39028: the leftmost column a draw may reach (the top edge is tested against 0 instead) */
    static int32_t &ClipLeft() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x38)); }
    /* 0x18C39060: the zoom of the object draws (float, multiplies the header offsets and the rounding) */
    static float &ZoomScale() { return GAME_VAR(float, (GFX_ADDR(S4R_viewState) + 0x70)); }
    /* 0x18C331B8: the factor a half-size draw multiplies the zoom with (float constant) */
    static const float &ZoomHalf() { return constants::kHalf; }
    /* 0x18C76318 points to the horizontal step (16.16) of the draws: a half-size draw halves it */
    static uint32_t &StepAddress() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_drawState) + 0x14)); }
    static int32_t &StepValue() { return GAME_VAR(int32_t, StepAddress()); }
    /* 0x18C76738 points to a table of dwords; the header indices select the width and height in it */
    static uint32_t &TableAddress() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0x1C)); }
    static int32_t TableAt(uint32_t index) { return GAME_VAR(int32_t, TableAddress() + index * 4); }
    /* 0x18C76724: the lowest byte address of the surface row window (the surface's first byte) */
    static int32_t &SurfaceLow() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_surfaceState) + 0x8)); }
    /* 0x18C7672C: the first byte address behind the surface */
    static int32_t &SurfaceHigh() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_surfaceState) + 0x10)); }
    /* 0x18C76728: the address of the surface pixel (0, 0) */
    static uint32_t &SurfaceBase() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0xC)); }
    /* 0x18C76720: the byte pitch of the surface rows */
    static int32_t &SurfacePitch() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_surfaceState) + 0x4)); }
    /* 0x18C76304: the width in bytes of the clip window of one row (used by the clipped draws only) */
    static int32_t &SurfaceClipWidth() { return GAME_VAR(int32_t, GFX_ADDR(S4R_drawState)); }
    /* 0x18C3A030: the start value of the horizontal phase accumulator (16.16) */
    static int32_t &Phase0() { return reinterpret_cast<int32_t &>(S4R_renderMask); }
    /* 0x18C76758: the pixel table (256 16-bit pixels) of the second draw; the draw is skipped while it is NULL */
    static uint32_t &SecondPalette() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_engineCallbacks) + 0x1C)); }
    /* 0x18C7631C: a table of 256 pointers, indexed by the flag byte of the record; the pointer is the second draw's data */
    static uint32_t &FlagTable(uint8_t flag) { return GAME_VAR(uint32_t, GFX_ADDR(S4R_accessoryIcons) + flag * 4); }
};

} /* namespace engine::gfxengine::objectdraw */

#endif

/*
 * DdBltFx.hpp - the DDBLTFX of the solid fills of GfxEngine.dll (0x64 bytes: dwSize at +0x00, dwFillColor at +0x50).
 */
#ifndef S4R_ENGINE_GFXENGINE_DDBLTFX_HPP
#define S4R_ENGINE_GFXENGINE_DDBLTFX_HPP

#include <stddef.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"

namespace engine::gfxengine {

class DdBltFx {
public:
    uint32_t size;                 /* +0x00 dwSize (0x64) */
    uint32_t reserved04[19];       /* +0x04 */
    uint32_t fillColor;            /* +0x50 dwFillColor */
    uint32_t reserved54[4];        /* +0x54 */

    /* 0x18C03330, thiscall, returns this: zeroes the object and sets dwSize */
    DdBltFx *Construct();
    /* 0x18C03350, thiscall, ret 0x10: packs the colour into fillColor as 555 (is555 != 0) or 565; returns it */
    uint32_t SetFillColor(int32_t red, int32_t green, int32_t blue, uint8_t is555);
    /* 0x18C03410, thiscall, ret 0x10 (name is a guess from the job): packs the colour as 4444 (alpha in the top nibble,
     * then red, green, blue; each channel scaled by 15/255), stores it in fillColor and returns it */
    uint32_t SetFillColor4444(int32_t red, int32_t green, int32_t blue, int32_t alpha);
    /* the first call constructs the object (bit 0 of guard is set first) */
    void EnsureConstructed(uint8_t &guard);

    /* the low 16 bits of value * factor as the original computes them (fild; fmul dword; fistp qword) */
    static uint32_t ScaleChannel(int32_t value, float factor);

    /* the static objects of SolidColorFillGuiSurface and SolidColorFillGuiSurfaceRect, with their guard bytes */
    static DdBltFx &GuiFill() { return GAME_VAR(DdBltFx, (GFX_ADDR(S4R_guiFill) + 0x100)); }
    static DdBltFx &GuiRectFill() { return GAME_VAR(DdBltFx, (GFX_ADDR(S4R_guiFill) + 0x8)); }
    static uint8_t &GuiFillGuard() { return GAME_VAR(uint8_t, GFX_ADDR(S4R_guiFill)); }
    static uint8_t &GuiRectFillGuard() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_guiFill) + 0x168)); }
    /* 0x18C40890: the DDBLTFX of the solid fills that have none (GfxSurface::FillSurface and FillRect) */
    static DdBltFx &StaticFill() { return GAME_VAR(DdBltFx, GFX_ADDR(S4R_staticFill)); }
    /* the two solid fills of the surface and cache code, and the one of the present path */
    static DdBltFx &FillA() { static DdBltFx value = {}; return value; }
    static DdBltFx &FillB() { static DdBltFx value = {}; return value; }
    static DdBltFx &PresentFill() { return GAME_VAR(DdBltFx, (GFX_ADDR(S4R_objectRecords) + 0x5C4)); }
};
static_assert(offsetof(DdBltFx, fillColor) == 0x50, "DdBltFx::fillColor");
static_assert(sizeof(DdBltFx) == 0x64, "DdBltFx is a DDBLTFX");

/* hook entry of DdBltFx::SetFillColor4444 (0x18C03410, thiscall, ret 0x10) */
uint32_t CC_THISCALL S4R_DdBltFx_SetFillColor4444(DdBltFx *self, int32_t red, int32_t green, int32_t blue, int32_t alpha);

} /* namespace engine::gfxengine */

#endif

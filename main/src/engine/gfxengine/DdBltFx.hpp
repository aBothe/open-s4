/*
 * DdBltFx.hpp - the DDBLTFX of the solid fills of GfxEngine.dll (0x64 bytes: dwSize at +0x00, dwFillColor at +0x50).
 */
#ifndef S4R_ENGINE_GFXENGINE_DDBLTFX_HPP
#define S4R_ENGINE_GFXENGINE_DDBLTFX_HPP

#include <stddef.h>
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
    /* the first call constructs the object and registers exitStub (bit 0 of guard is set first) */
    void EnsureConstructed(uint8_t &guard, uint32_t exitStub);

    /* the low 16 bits of value * factor as the original computes them (fild; fmul dword; fistp qword) */
    static uint32_t ScaleChannel(int32_t value, float factor);

    /* the static objects of SolidColorFillGuiSurface and SolidColorFillGuiSurfaceRect, with their guard bytes */
    static DdBltFx &GuiFill() { return GAME_VAR(DdBltFx, 0x18C65E60); }
    static DdBltFx &GuiRectFill() { return GAME_VAR(DdBltFx, 0x18C65D68); }
    static uint8_t &GuiFillGuard() { return GAME_VAR(uint8_t, 0x18C65D60); }
    static uint8_t &GuiRectFillGuard() { return GAME_VAR(uint8_t, 0x18C65EC8); }
};
static_assert(offsetof(DdBltFx, fillColor) == 0x50, "DdBltFx::fillColor");
static_assert(sizeof(DdBltFx) == 0x64, "DdBltFx is a DDBLTFX");

} /* namespace engine::gfxengine */

#endif

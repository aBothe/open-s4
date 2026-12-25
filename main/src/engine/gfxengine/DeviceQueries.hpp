/*
 * DeviceQueries.hpp - the small functions of GfxEngine.dll that ask the current device (0x18C664F4).
 */
#ifndef S4R_ENGINE_GFXENGINE_DEVICEQUERIES_HPP
#define S4R_ENGINE_GFXENGINE_DEVICEQUERIES_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/gfxengine/ShadeFormat.hpp"

namespace engine::gfxengine {

class GfxDevice;

class DeviceQueries {
public:
    /* 0x18C0F490, cdecl: with a device and its landscape surface, 0x18C0E980 (thiscall on the device); else false */
    static bool BlitFrameToDib(HWND hwnd, uint32_t dib);
    /* 0x18C0DE80, thiscall on the device, full eax */
    static ShadeFormat ShadeFormatOf(const GfxDevice *device);
    /* 0x18C0F4E0 and 0x18C0F500, no arguments: 1 when the device exists and its byte +0x6F5 (+0x6F4) is set, else 0 */
    static int32_t IsFlag6F5Set();
    static int32_t IsFlag6F4Set();

    /* the colour class (0x18C39024): 1 or 2, the global GetGfxMode returns */
    static int32_t &ColourClass() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_viewState) + 0x34)); }
};

} /* namespace engine::gfxengine */

#endif

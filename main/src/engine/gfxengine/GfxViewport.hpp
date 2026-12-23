/*
 * GfxViewport.hpp - the viewport that the device keeps at +0x1C (the first four dwords of a D3DVIEWPORT7: x, y, width,
 * height; this function does not write the two depth values after them) and 0x18C0E910, which sets it on the landscape
 * and on the object Direct3D device.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXVIEWPORT_HPP
#define S4R_ENGINE_GFXENGINE_GFXVIEWPORT_HPP

#include <stddef.h>
#include "msvc6.h"

namespace engine::gfxengine {

class GfxDevice;

struct GfxViewport {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;

    /* 0x18C0E910: thiscall on the device, ret 0x10. No caller reads eax. */
    static void CC_THISCALL Set(GfxDevice *device, int32_t x, int32_t y, int32_t width, int32_t height);
};
static_assert(sizeof(GfxViewport) == 0x10, "GfxViewport");

} /* namespace engine::gfxengine */

#endif

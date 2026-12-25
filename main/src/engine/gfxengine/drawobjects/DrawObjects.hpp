/*
 * DrawObjects.hpp - GfxEngine.dll 0x18C11BB0, which draws the map's objects after the landscape.
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_DRAWOBJECTS_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_DRAWOBJECTS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::drawobjects {

class DrawObjects {
public:
    /* 0x18C11BB0 (cdecl, one argument of which the low byte is read: 0 main view, else camera; result in al) */
    static uint8_t CC_CDECL Run(uint32_t cameraView);
};

} /* namespace engine::gfxengine::drawobjects */

#endif

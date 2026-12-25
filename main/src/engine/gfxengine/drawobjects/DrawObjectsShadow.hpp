/*
 * DrawObjectsShadow.hpp - the check of DrawObjects against the original while the game runs.
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_DRAWOBJECTSSHADOW_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_DRAWOBJECTSSHADOW_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::drawobjects {

class DrawObjectsShadow {
public:
    /* The hook of 0x18C11BB0. S4REBUILD_OBJDIFF=N runs the original and the port on every Nth call and logs the
     * differences of the object draw calls and the result, with software object drawing also of the data section and
     * the surface pixels, both runs starting from the same state. S4REBUILD_OBJDIFF_CONTROL=1 runs the original twice
     * instead, which shows what differs without any port. */
    static uint8_t CC_CDECL Run(uint32_t cameraView);
};

} /* namespace engine::gfxengine::drawobjects */

#endif

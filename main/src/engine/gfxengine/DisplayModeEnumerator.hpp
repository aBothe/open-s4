/*
 * DisplayModeEnumerator.hpp - the two callbacks of the display mode enumeration (IsResolutionPossible): they mark the
 * 16 bit modes of the five resolutions in GfxDevice::resolutionPossible. Both originals have the same body.
 */
#ifndef S4R_ENGINE_GFXENGINE_DISPLAYMODEENUMERATOR_HPP
#define S4R_ENGINE_GFXENGINE_DISPLAYMODEENUMERATOR_HPP

#include <stdint.h>
#include "msvc6.h"
#include "engine/gfxengine/DisplayModeDesc.hpp"

namespace engine::gfxengine {

class DisplayModeEnumerator {
public:
    /* 0x18C100A0 (stdcall, ret 8): the callback of the surface34 enumeration */
    static uint32_t CC_STDCALL OnRenderTargetMode(const DisplayModeDesc *mode, void *context);
    /* 0x18C10180 (stdcall, ret 8): the callback of IDirectDraw::EnumDisplayModes (NT4 path) */
    static uint32_t CC_STDCALL OnDirectDrawMode(const DisplayModeDesc *mode, void *context);

private:
    /* 0 (stop) without a description, else 1 (continue) */
    static uint32_t Record(const DisplayModeDesc *mode);
};

} // namespace engine::gfxengine

#endif

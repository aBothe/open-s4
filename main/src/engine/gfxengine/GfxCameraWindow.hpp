/*
 * GfxCameraWindow.hpp - the camera window pass of RenderFrame (0x18C0586F..0x18C05A03 in 0x18C055C0).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXCAMERAWINDOW_HPP
#define S4R_ENGINE_GFXENGINE_GFXCAMERAWINDOW_HPP

#include "msvc6.h"
#include "engine/gfxengine/GfxDevice.hpp"

namespace engine::gfxengine {

class GfxCameraWindow {
public:
    /* draws the camera window when there is one. status gets the result of its blit. false: an error was reported and
     * RenderFrame returns false. */
    static bool Draw(uint32_t &status);

private:
    /* +0x144: the camera window is drawn only with it (the last GUI surface slot) */
    static void *Surface(GfxDevice *device)
    { return *reinterpret_cast<void **>(device->reserved110 + (0x144 - 0x110)); }
    /* +0x6FC: nonzero makes the object draw of the camera use the camera's triangle scale */
    static uint32_t Field6FC(GfxDevice *device)
    { return *reinterpret_cast<uint32_t *>(device->reserved6FC); }
    /* 0x18C407A0: the scale of the object draw */
    static uint32_t &ObjectScaleBits() { return GAME_VAR(uint32_t, 0x18C407A0); }
};

} /* namespace engine::gfxengine */

#endif

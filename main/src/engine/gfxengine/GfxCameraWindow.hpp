/*
 * GfxCameraWindow.hpp - the camera window pass of RenderFrame (0x18C0586F..0x18C05A03 in 0x18C055C0).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXCAMERAWINDOW_HPP
#define S4R_ENGINE_GFXENGINE_GFXCAMERAWINDOW_HPP

#include <stdint.h>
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
    { return device->guiSurfaces[13]; }
};

} /* namespace engine::gfxengine */

#endif

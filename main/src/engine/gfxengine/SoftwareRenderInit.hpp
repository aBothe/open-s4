/*
 * SoftwareRenderInit.hpp - 0x18C0DD10, the init of the software renderer (the counterpart of InitHardware 0x18C0DEA0).
 */
#ifndef S4R_ENGINE_GFXENGINE_SOFTWARERENDERINIT_HPP
#define S4R_ENGINE_GFXENGINE_SOFTWARERENDERINIT_HPP

#include <stdint.h>

namespace engine::gfxengine {

class GfxDevice;

class SoftwareRenderInit {
public:
    /* 0x18C0DD10 (thiscall on the device, no stack arguments, bool in al). Static: the device is passed in. */
    static bool Run(GfxDevice *device);

private:
    /* 0x18C0DE80 (thiscall on the device): 2 when initFlag6F5 is set, else 1 for the colour class 1, else 0 */
    static uint32_t TableMode(const GfxDevice *device);
};

} // namespace engine::gfxengine

#endif

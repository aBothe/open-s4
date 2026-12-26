/* HardwareProbe.hpp - the pieces of IsHardwareRenderingAvailable (0x18C07720) */
#ifndef S4R_ENGINE_GFXENGINE_HARDWAREPROBE_HPP
#define S4R_ENGINE_GFXENGINE_HARDWAREPROBE_HPP

#include "msvc6.h"
#include "engine/IGfxEngine.hpp"

namespace engine::gfxengine {

class GfxDevice;

class HardwareProbe {
public:
    /* the configuration in place during the probe: f00 1, the raw object bit, the mode and the size of 'saved', the rest 0 */
    static engine::SGfxRenderConfiguration Config(const engine::SGfxRenderConfiguration &saved)
    {
        engine::SGfxRenderConfiguration probe;
        probe.f00 = 1;
        probe.fullscreen = false;
        probe.guiMode = false;
        probe.isNT4 = false;
        probe.flags = GraphicsFlags::ObjectHardwareBit;
        probe.mode = saved.mode;
        probe.hwnd = 0;
        probe.width = saved.width;
        probe.height = saved.height;
        probe.x = 0;
        probe.y = 0;
        probe.f20 = 0;
        probe.f24 = 0;
        return probe;
    }

    /* 0x18C01000, thiscall (the device), three stack arguments, ret 0xC: the result is the error code (0 when hardware
     * rendering is possible) and the out byte tells whether hardware object rendering is possible */
    static uint32_t Run(GfxDevice *dev, uint8_t *outObjectHardwarePossible, uint32_t dwordAtCfgPlusOne, HWND hwnd);
};

/* hook entry (0x18C01000, thiscall): installed by GfxEngineHooks.cpp */
uint32_t CC_THISCALL S4R_HardwareProbe_Run(GfxDevice *dev, uint8_t *outObjectHardwarePossible, uint32_t dwordAtCfgPlusOne, HWND hwnd);

} /* namespace engine::gfxengine */

#endif

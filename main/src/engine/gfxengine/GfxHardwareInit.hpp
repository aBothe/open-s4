/*
 * GfxHardwareInit.hpp - GfxHardwareInit: the steps of 0x18C0DEA0, the hardware init of the render engine
 * (GfxDevice_InitHardware.cpp). InitHardware (GfxDevice_InitHardware.hpp) calls Run.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXHARDWAREINIT_HPP
#define S4R_ENGINE_GFXENGINE_GFXHARDWAREINIT_HPP

#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDeviceFields.hpp"

namespace engine::gfxengine {

class GfxHardwareInit {
public:
    static bool Run(GfxDevice *device);

private:
    static bool CreateLandscapeTextures(GfxDevice *device, uint32_t size);
    static bool CreateObjectTextures(GfxDevice *device);
    static void CreateRenderers(GfxDeviceFields *device);
    static void SetObjectStates(GfxDeviceFields *device);
    static void SetupDrawTables(GfxDevice *device);
    static bool CreatePictureManagers(GfxDeviceFields *device);
    static bool CreateCacheSurfaces(GfxDeviceFields *device);
};

} // namespace engine::gfxengine

#endif

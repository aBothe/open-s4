/*
 * GfxDeviceLifetime.hpp - GfxDeviceLifetime: the constructor 0x18C0EE50 and the destructor 0x18C0EF70 (rebuilt) of the
 * device object. In the original thiscall members of the device.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXDEVICELIFETIME_HPP
#define S4R_ENGINE_GFXENGINE_GFXDEVICELIFETIME_HPP

#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDeviceFields.hpp"

namespace engine::gfxengine {

class GfxDeviceLifetime {
public:
    static GfxDevice *Construct(GfxDevice *device);
    static void Destruct(GfxDevice *device);

private:
    static void ReleaseManagers(GfxDeviceFields *device);
    static void ReleaseDrawBuffers(GfxDeviceFields *device);
    static void ReleaseSurfaces(GfxDeviceFields *device);
};

/* hook entries (thiscall) */
GfxDevice *CC_THISCALL S4R_GfxDeviceLifetime_Construct(GfxDevice *device);
void CC_THISCALL S4R_GfxDeviceLifetime_Destruct(GfxDevice *device);

} // namespace engine::gfxengine

#endif

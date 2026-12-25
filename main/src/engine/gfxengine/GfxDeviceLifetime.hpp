/*
 * GfxDeviceLifetime.hpp - GfxDeviceLifetime: the constructor 0x18C0EE50 and the destructor 0x18C0EF70 (rebuilt) of the
 * device object. In the original thiscall members of the device.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXDEVICELIFETIME_HPP
#define S4R_ENGINE_GFXENGINE_GFXDEVICELIFETIME_HPP

#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDeviceFields.hpp"

namespace engine::gfxengine {

class GfxDeviceLifetime {
public:
    static GfxDevice *Construct(GfxDevice *device);
    static void Destruct(GfxDevice *device);
    /* 0x18C0F400 (cdecl, ret 0, bool in al): the render device teardown. GUESS: the name comes from its job. */
    static bool ReleaseDevice();
    /* the bytes of the render configuration copy that ReleaseDevice reads: the fullscreen flag (byte 1 of RenderConfig(),
     * 0x18C38FC9) and the isNT4 flag (byte 3, 0x18C38FCB; the NT4 path releases the DirectDraw object) */
    static uint8_t &FullscreenByte() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_renderConfig) + 0x1)); }
    static uint8_t &IsNT4Byte() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_renderConfig) + 0x3)); }

private:
    static void ReleaseManagers(GfxDeviceFields *device);
    static void ReleaseDrawBuffers(GfxDeviceFields *device);
    static void ReleaseSurfaces(GfxDeviceFields *device);
};

/* hook entries (thiscall) */
GfxDevice *CC_THISCALL S4R_GfxDeviceLifetime_Construct(GfxDevice *device);
void CC_THISCALL S4R_GfxDeviceLifetime_Destruct(GfxDevice *device);
bool CC_CDECL S4R_GfxDeviceLifetime_ReleaseDevice();

} // namespace engine::gfxengine

#endif

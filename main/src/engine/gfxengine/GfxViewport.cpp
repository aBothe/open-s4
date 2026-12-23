/*
 * GfxViewport.cpp - 0x18C0E910 of GfxEngine.dll: sets the viewport of the two Direct3D devices.
 */
#include "s4.h"
#include "engine/gfxengine/GfxViewport.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

namespace {

/* IDirect3DDevice7::SetViewport, slot 13 (+0x34), COM stdcall */
inline uint32_t SetDeviceViewport7(void *d3d, GfxViewport *viewport)
{
    typedef uint32_t(CC_STDCALL *Fn)(void *, GfxViewport *);
    return (*static_cast<Fn *const *>(d3d))[13](d3d, viewport);
}

} /* namespace */

void CC_THISCALL GfxViewport::Set(GfxDevice *device, int32_t x, int32_t y, int32_t width, int32_t height)
{
    /* GfxDevice.hpp keeps +0x18..0x33 in reserved18: the object device at +0x18, the viewport at +0x1C. surface14
     * (+0x14) is the landscape Direct3D device (GfxDevice_InitHardware.cpp). */
    GfxViewport *viewport = reinterpret_cast<GfxViewport *>(device->reserved18 + (0x1C - 0x18));
    viewport->y = y;
    viewport->width = width;
    viewport->x = x;
    viewport->height = height;

    void *landscape = device->surface14;
    if (landscape == NULL)
        return;
    uint32_t hr = SetDeviceViewport7(landscape, viewport);
    if (hr != 0) {
        ReportError(hr, "SetLandscapeViewport");
        return;
    }
    void *objects = *reinterpret_cast<void **>(device->reserved18);
    if (objects == NULL)
        return;
    hr = SetDeviceViewport7(objects, viewport);
    if (hr != 0)
        ReportError(hr, "SetObjectViewport");
}

} /* namespace engine::gfxengine */

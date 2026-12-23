/*
 * DeviceQueries.cpp - see DeviceQueries.hpp.
 */
#include "s4.h"
#include "engine/gfxengine/DeviceQueries.hpp"
#include "engine/gfxengine/GfxDevice.hpp"

namespace engine::gfxengine {

bool DeviceQueries::BlitFrameToDib(HWND hwnd, uint32_t dib)
{
    GfxDevice *device = GfxDevice::Current();
    if (device == NULL || device->landscapeSurface == NULL)
        return false;
    /* 0x18C0E980, thiscall, ret 8, not rebuilt: returns al */
    return ((bool(CC_THISCALL *)(GfxDevice *, HWND, uint32_t))0x18C0E980)(device, hwnd, dib);
}

ShadeFormat DeviceQueries::ShadeFormatOf(const GfxDevice *device)
{
    if (device->initFlag6F5 != 0)
        return ShadeFormat::Argb4444;
    return ColourClass() == 1 ? ShadeFormat::Rgb555 : ShadeFormat::Rgb565;
}

int32_t DeviceQueries::IsFlag6F5Set()
{
    const GfxDevice *device = GfxDevice::Current();
    return device != NULL && device->initFlag6F5 != 0 ? 1 : 0;
}

int32_t DeviceQueries::IsFlag6F4Set()
{
    const GfxDevice *device = GfxDevice::Current();
    return device != NULL && device->initFlag6F4 != 0 ? 1 : 0;
}

} /* namespace engine::gfxengine */

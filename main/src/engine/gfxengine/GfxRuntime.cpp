/* GfxRuntime.cpp - the device functions of GfxRuntime.hpp, out of line because their classes include that header. */
#include "engine/gfxengine/GfxDeviceCleanup.hpp"
#include "engine/gfxengine/GfxDeviceLifetime.hpp"
#include "engine/gfxengine/GfxFramePresenter.hpp"
#include "engine/gfxengine/GfxRuntime.hpp"

namespace engine::gfxengine {

void *GfxRuntime::DeviceCtor(void *self)
{ return S4R_GfxDeviceLifetime_Construct(static_cast<GfxDevice *>(self)); }

void GfxRuntime::DeviceDtor(void *self)
{ S4R_GfxDeviceLifetime_Destruct(static_cast<GfxDevice *>(self)); }

void GfxRuntime::DeviceCleanup(void *self)
{ GfxDeviceCleanup::Release(static_cast<GfxDevice *>(self)); }

bool GfxRuntime::DeviceRenderFrame(void *device)
{ return S4R_GfxFramePresenter_Present(static_cast<GfxDevice *>(device)); }

} // namespace engine::gfxengine

/*
 * GfxDeviceCleanup.cpp - 0x18C01E90 of GfxEngine.dll.
 */
#include "s4.h"
#include "engine/gfxengine/GfxDeviceCleanup.hpp"

namespace engine::gfxengine {

void GfxDeviceCleanup::DestroyWrapper(GfxSurface *&wrapper)
{
    if (wrapper != NULL) {
        wrapper->vtable->Destroy(wrapper);
        GfxDelete(wrapper);
        wrapper = NULL;
    }
}

void GfxDeviceCleanup::Release(GfxDevice *device)
{
    if (device->surface14 != NULL) {
        device->surface14->vtable->Release(device->surface14);
        device->surface14 = NULL;
    }
    DestroyWrapper(device->primarySurface);
    DestroyWrapper(device->testSurface);
    if (device->surface10 != NULL) {
        device->surface10->vtable->Release(device->surface10);
        device->surface10 = NULL;
    }
    if (device->surface34 != NULL) {
        device->surface34->vtable->Release(device->surface34);
        device->surface34 = NULL;
    }
    if (device->dd != NULL) {
        /* IUnknown::Release, slot 2 (IDirectDraw7::VTable does not name it) */
        typedef uint32_t(CC_STDCALL *ReleaseFn)(engine::directx::IDirectDraw7 *self);
        reinterpret_cast<ReleaseFn>(device->dd->vtable->slot0To3[2])(device->dd);
        device->dd = NULL;
        DirectDrawGlobal() = NULL;
    }
}

} /* namespace engine::gfxengine */

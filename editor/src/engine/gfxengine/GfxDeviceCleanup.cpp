/*
 * GfxDeviceCleanup.cpp - 0x18C01E90 of GfxEngine.dll.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/GfxDeviceCleanup.hpp"
#include "engine/gfxengine/misc/PerformanceDisplayOverlay.hpp"
#include "engine/gfxengine/opengl/hardware/TriangleRenderer.hpp"

namespace engine::gfxengine {

void GfxDeviceCleanup::DestroyWrapper(GfxSurface *&wrapper)
{
    if (wrapper != NULL) {
        wrapper->Destroy();
        GfxDelete(wrapper);
        wrapper = NULL;
    }
}

void GfxDeviceCleanup::Release(GfxDevice *device)
{
    delete device->landscapeRenderer;
    device->landscapeRenderer = NULL;
    ::engine::gfxengine::misc::PerformanceDisplayOverlay::Release(); /* the rebuild's own surface, gone before the DirectDraw object */
    DestroyWrapper(device->primarySurface);
    DestroyWrapper(device->testSurface);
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

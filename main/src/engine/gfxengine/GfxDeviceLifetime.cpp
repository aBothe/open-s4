/*
 * GfxDeviceLifetime.cpp - 0x18C0EE50 and 0x18C0EF70 (rebuilt). The array loops of the destructor run from the highest
 * index down, as in the original.
 *
 * Callees at their addresses (thiscall, no stack arguments): 0x18C10260 (GfxCursor constructor), 0x18C27750 (clears the
 * landscape texture table). The manager destructors (0x18C035A0 and its jump 0x18C0F340) are CloseSurface0.
 */
#include "engine/gfxengine/opengl/hardware/TriangleRenderer.hpp"
#include "engine/gfxengine/GfxCursor.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"
#include "engine/WinApi.hpp"
#include <string.h>
#include "s4.h"
#include "engine/gfxengine/GfxDeviceLifetime.hpp"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/GfxCursorState.hpp"
#include "engine/gfxengine/GfxDrawBuffers.hpp"
#include "engine/gfxengine/misc/PerformanceDisplayOverlay.hpp"
#include "engine/gfxengine/GfxPixelState.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"

namespace engine::gfxengine {

namespace {

/* IUnknown::Release (stdcall, slot 2) */
inline void Release(void *com) { ((uint32_t(CC_STDCALL *)(void *))(*(void ***)com)[2])(com); }
/* IDirectDrawClipper::SetHWnd(0, NULL) (stdcall, slot 8) */
inline void DetachWindow(void *clipper)
{ ((uint32_t(CC_STDCALL *)(void *, uint32_t, void *))(*(void ***)clipper)[8])(clipper, 0, NULL); }

/* a surface wrapper: its destructor, then delete */
inline void DeleteSurface(GfxSurface *&surface)
{
    if (surface != NULL) {
        GfxSurfaceCalls::Destroy(surface);
        GfxRuntime::Delete(surface);
        surface = NULL;
    }
}

/* unlocks the surfaces of a manager, then its destructor and delete */
inline void DeleteManager(void *&slot)
{
    if (slot == NULL)
        return;
    GfxCacheManager *manager = static_cast<GfxCacheManager *>(slot);
    if (manager->surface4Locked != 0)
        manager->UnlockSurface4();
    if (manager->surface0Locked != 0)
        manager->UnlockSurface0();
    manager->CloseSurface0();
    GfxRuntime::Delete(manager);
    slot = NULL;
}

} /* namespace */

GfxDevice *GfxDeviceLifetime::Construct(GfxDevice *gfxDevice)
{
    GfxDeviceFields *device = GfxDeviceFields::Of(gfxDevice);
    engine::gfxengine::S4R_GfxCursor_Construct(reinterpret_cast<engine::gfxengine::GfxCursor *>(device->moveCursor));
    engine::gfxengine::S4R_GfxCursor_Construct(reinterpret_cast<engine::gfxengine::GfxCursor *>(device->zoomCursor));

    device->unknown714 = 0x7D0;
    device->flipPending = 0;
    device->flipPrimary = 0;
    device->textureHq = 0;
    device->unknown70C = 0;
    device->cacheCount = 0;
    device->renderingStopped = 0;
    device->unknown708 = 0;
    device->unknown704 = 0;
    memset(device->resolutionPossible, 0, sizeof(device->resolutionPossible));
    device->initFlag6F5 = 0;
    device->initFlag6F4 = 0;
    device->rebuiltSinceLastCheck = 1;
    GfxPixelState::ColourClass() = 0;
    memset(device->surfaces110, 0, sizeof(device->surfaces110));

    engine::gfxengine::landscape::S4R_TextureBatch_ClearTable(gfxDevice);

    device->dd = NULL;
    device->renderTarget = NULL;
    device->primarySurface = NULL;
    device->finalRenderSurface = NULL;
    device->landscapeSurface = NULL;
    device->minimapSurface = NULL;
    device->minimapAreaSurface = NULL;
    device->testSurface = NULL;
    device->moveCursorSurface = NULL;
    device->zoomCursorSurface = NULL;
    device->clipper2 = NULL;
    device->primaryClipper = NULL;
    device->unused10 = 0;
    device->landscapeRenderer = NULL;
    device->objectRenderer = NULL;
    device->vertices = NULL;
    for (int i = 0; i < 2; i++) {
        device->objectTextures[i] = NULL;
        device->objectTexturesSystem[i] = NULL;
        device->pictureManagers[i] = NULL;
    }
    for (uint32_t i = 0; i < GfxDeviceFields::kCacheCount; i++) {
        device->cacheSurfaces[i] = NULL;
        device->cacheManagers[i] = NULL;
    }
    GFX_TRACE("GFX ENGINE: DD interface successfully created!");
    return gfxDevice;
}

/* the cache managers and cache surfaces, then the picture managers and object textures */
void GfxDeviceLifetime::ReleaseManagers(GfxDeviceFields *device)
{
    for (int i = GfxDeviceFields::kCacheCount - 1; i >= 0; i--) {
        DeleteManager(device->cacheManagers[i]);
        if (device->cacheSurfaces[i] != NULL) {
            Release(device->cacheSurfaces[i]);
            device->cacheSurfaces[i] = NULL;
        }
    }
    for (int i = 1; i >= 0; i--) {
        DeleteManager(device->pictureManagers[i]);
        DeleteSurface(device->objectTexturesSystem[i]);
        DeleteSurface(device->objectTextures[i]);
    }
}

void GfxDeviceLifetime::ReleaseDrawBuffers(GfxDeviceFields *device)
{
    if (GfxDrawBuffers::Unknown11E4() != NULL) {
        GfxRuntime::Delete(GfxDrawBuffers::Unknown11E4());
        GfxDrawBuffers::Unknown11E4() = NULL;
        memset(GfxDrawBuffers::TextureTable(), 0, GfxDrawBuffers::kTextureCount * sizeof(uint32_t));
    }
    for (int i = GfxDrawBuffers::kTextureCount - 1; i >= 0; i--) {
        DeleteSurface(device->landscapeTextures[i]);
        GfxDrawBuffers::TextureTable()[i] = 0;
    }
}

void GfxDeviceLifetime::ReleaseSurfaces(GfxDeviceFields *device)
{
    ::engine::gfxengine::misc::PerformanceDisplayOverlay::Release(); /* the rebuild's own surface */
    DeleteSurface(device->moveCursorSurface);
    for (int i = 13; i >= 0; i--)
        DeleteSurface(device->surfaces110[i]);
}

void GfxDeviceLifetime::Destruct(GfxDevice *gfxDevice)
{
    GfxDeviceFields *device = GfxDeviceFields::Of(gfxDevice);
    ReleaseManagers(device);

    if (GfxCursorState::CursorClipped() != 0) {
        engine::winapi::user32::ClipCursor(NULL);
        GfxCursorState::CursorClipped() = 0;
    }
    if (GfxCursorState::CursorShown() == 0) {
        engine::winapi::user32::ShowCursor(TRUE);
        GfxCursorState::CursorShown() = 1;
    }
    if (GfxCursorState::ClassCursor() != 0) {
        engine::winapi::user32::SetClassLongA(RenderConfig().hwnd, -12 /* GCL_HCURSOR */, (LONG)GfxCursorState::ClassCursor());
        engine::winapi::user32::SetCursor((HCURSOR)(uintptr_t)GfxCursorState::ClassCursor());
        GfxCursorState::ClassCursor() = 0;
    }
    if (device->primaryClipper != NULL) {
        DetachWindow(device->primaryClipper);
        Release(device->primaryClipper);
        device->primaryClipper = NULL;
    }
    if (device->clipper2 != NULL) {
        DetachWindow(device->clipper2);
        Release(device->clipper2);
        device->clipper2 = NULL;
    }

    ReleaseDrawBuffers(device);
    ReleaseSurfaces(device);

    if (device->primaryClipper != NULL) /* NULL by now; the original repeats these */
        Release(device->primaryClipper);
    if (device->clipper2 != NULL)
        Release(device->clipper2);
    delete device->objectRenderer;
    delete device->landscapeRenderer;

    DeleteSurface(device->zoomCursorSurface);
    DeleteSurface(device->moveCursorSurface);
    DeleteSurface(device->landscapeSurface);
    if (device->finalRenderSurface != NULL) {
        if (!GfxSurfaceCalls::Slot50(device->finalRenderSurface))
            GfxSurfaceCalls::Destroy(device->finalRenderSurface);
        GfxRuntime::Delete(device->finalRenderSurface);
        device->finalRenderSurface = NULL;
    }
    DeleteSurface(device->minimapSurface);
    DeleteSurface(device->minimapAreaSurface);
    DeleteSurface(device->primarySurface);
    if (device->testSurface != NULL) { /* deleted without its destructor */
        GfxRuntime::Delete(device->testSurface);
        device->testSurface = NULL;
    }
    if (device->renderTarget != NULL)
        Release(device->renderTarget);

    void *vertices = device->vertices;
    device->dd = NULL; /* not released */
    device->renderTarget = NULL;
    device->primaryClipper = NULL;
    device->unused10 = 0;
    device->landscapeRenderer = NULL;
    device->objectRenderer = NULL;
    if (vertices != NULL) {
        GfxRuntime::Delete(vertices);
        device->vertices = NULL;
        GfxDrawBuffers::VertexCursorLimit() = 0;
        landscape::VertexEnd() = 0;
    }
    if (GfxDrawBuffers::LuminanceAllocation() != NULL) {
        GfxRuntime::Delete(GfxDrawBuffers::LuminanceAllocation());
        GfxDrawBuffers::LuminanceAllocation() = NULL;
        GfxDrawBuffers::LuminanceTables() = 0;
    }
    GFX_TRACE("GFX ENGINE: DD interface successfully destroyed!");
}

GfxDevice *CC_THISCALL S4R_GfxDeviceLifetime_Construct(GfxDevice *device)
{
    return GfxDeviceLifetime::Construct(device);
}

void CC_THISCALL S4R_GfxDeviceLifetime_Destruct(GfxDevice *device)
{
    GfxDeviceLifetime::Destruct(device);
}

/* 0x18C0F400 (cdecl, ret 0): the render device teardown, bool in al. The flags of the global render configuration
 * (0x18C38FC9 and 0x18C38FCB, bytes of the copy at 0x18C38FC8) choose the object to release first: the DirectDraw
 * object at +0x04 when the second flag is set, else the render target at +0x34; each is released through its
 * vtable slot 0x4C (stdcall, the object is the only argument). Then the device is destroyed and the global cleared. */
bool GfxDeviceLifetime::ReleaseDevice()
{
    GFX_TRACE("GFX ENGINE: Begin destroying DD interface object.");

    GfxDevice *device = GfxDevice::Current();
    if (device != NULL && FullscreenByte() != 0) {
        void *target = IsNT4Byte() != 0 ? device->dd : NULL;
        if (target == NULL)
            target = device->surface34;
        if (target != NULL) {
            void **vtable = *reinterpret_cast<void ***>(target);
            ((void(CC_STDCALL *)(void *))vtable[0x4C / 4])(target);
        }
        device = GfxDevice::Current();
    }

    if (device == NULL) {
        GFX_TRACE("GFX ENGINE: Engine is not initialized!");
        return false;
    }
    GfxRuntime::DeviceDtor(device);
    GfxRuntime::Delete(device);
    GfxDevice::Current() = NULL;
    return true;
}

bool CC_CDECL S4R_GfxDeviceLifetime_ReleaseDevice()
{
    return GfxDeviceLifetime::ReleaseDevice();
}

} // namespace engine::gfxengine

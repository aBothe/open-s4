/*
 * GfxRuntime.hpp - GfxRuntime: the runtime helpers of GfxEngine.dll (its error report, its C++ heap, DirectDrawCreate
 * and the device's lifetime functions). The heap and DirectDrawCreate go through the DLL's import table, as its
 * one-jump stubs do. The free functions of GfxEngineGlobals.hpp forward to these members.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXRUNTIME_HPP
#define S4R_ENGINE_GFXENGINE_GFXRUNTIME_HPP

#include "msvc6.h"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/GfxSurfaceFactory.hpp"

namespace engine::gfxengine {

struct GfxRuntime {
    /* 0x18C0FC80, cdecl: a bare ret in this release DLL; the calls are kept in the rebuilt code */
    static void ReportError(uint32_t, const char *) {}

    static void *New(uint32_t size)                             /* the stub 0x18C2FF00: MSVCRT operator new */
    { return ((void *(CC_CDECL *)(uint32_t))IAT_PTR(0x18C3106C))(size); }

    static void Delete(void *p)                                 /* the stub 0x18C2FEE8: MSVCRT free */
    { ((void(CC_CDECL *)(void *))IAT_PTR(0x18C31064))(p); }

    /* 0x18C04390, cdecl (rebuilt: GfxSurfaceFactory) */
    static GfxSurface *NewSurface(bool isNT4)
    { return GfxSurfaceFactory::Create(isNT4); }

    /* DirectDrawCreate (ddraw.dll, the stub 0x18C2FEDC) */
    static uint32_t DirectDrawCreate(void **dd)
    { return ((uint32_t(CC_STDCALL *)(void *, void **, void *))IAT_PTR(0x18C31008))(NULL, dd, NULL); }

    /* 0x18C0EE50 (rebuilt: GfxDeviceLifetime::Construct), thiscall, returns this */
    static void *DeviceCtor(void *self) { return ((void *(CC_THISCALL *)(void *))0x18C0EE50)(self); }
    /* 0x18C0EF70 (rebuilt: GfxDeviceLifetime::Destruct), thiscall */
    static void DeviceDtor(void *self) { ((void(CC_THISCALL *)(void *))0x18C0EF70)(self); }
    /* 0x18C01E90, thiscall (rebuilt: the cleanup of the software creator) */
    static void DeviceCleanup(void *self) { ((void(CC_THISCALL *)(void *))0x18C01E90)(self); }
    /* 0x18C0EA50 (rebuilt: GfxFramePresenter::Present), thiscall on the device */
    static bool DeviceRenderFrame(void *device) { return ((bool(CC_THISCALL *)(void *))0x18C0EA50)(device); }
};

} // namespace engine::gfxengine

#endif

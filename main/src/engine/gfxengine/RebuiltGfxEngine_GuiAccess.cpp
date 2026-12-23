/*
 * RebuiltGfxEngine_GuiAccess.cpp - the GUI surface access of GfxEngine.dll (the wrappers of the IDirectDrawSurface
 * calls of the GUI surfaces at GfxDevice +0x110 .. +0x144, 14 entries, index 0..13), rebuilt from the listings of the
 * DLL. Every export takes the IGfxEngine object first (stdcall) and does not read it: the rebuilt functions are static
 * members of RebuiltGfxEngine, and the trampolines drop the first argument.
 *
 *   BeginWriteToSurface              0x18C082F0  stdcall, ret 0xC (this, index, lockArg)   returns the locked pointer or 0
 *   EndWriteToSurface                0x18C083F0  stdcall, ret 0x8 (this, index)            returns TRUE when unlocked
 *   GetGuiSurfaceDC                  0x18C087E0  stdcall, ret 0xC (this, index, HDC *)     returns TRUE
 *   ReleaseGuiSurfaceDC              0x18C088D0  stdcall, ret 0xC (this, index, HDC)       returns TRUE when the HRESULT is 0
 *   SolidColorFillGuiSurface         0x18C10720  stdcall, ret 0x14 (this, index, r, g, b)  fills the whole surface
 *   SolidColorFillGuiSurfaceRect     0x18C10800  stdcall, ret 0x24 (this, index, r, g, b, left, top, right, bottom)
 *   BlitFrameToDIB                   0x18C05DB0  stdcall, ret 0x8 (this, dib)              calls 0x18C0F490 with the window
 *
 * The slots and the calls of the surface wrappers are in GuiSurfaceSlots, the DDBLTFX of the fills in DdBltFx.
 */
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/DdBltFx.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GuiSurfaceSlots.hpp"

namespace engine::gfxengine {

/* 0x18C082F0: BeginWriteToSurface (stdcall, ret 0xC: this, index, lockArg). Restores the lost surfaces when the surface
 * at index is lost, then locks the surface with its Lock-like slot (+0x1C: lockArg, &out, flags 1). Returns the pointer
 * the lock wrote when the HRESULT is 0, else 0. The original's 'out' is the index argument's stack slot: the value
 * returned on a successful lock where the slot is not written is the index, which is kept here. */
uint32_t RebuiltGfxEngine::BeginWriteToSurface(int index, uint32_t lockArg)
{
    GfxDevice *dev = GfxDevice::Current();
    GfxSurface *surface = GuiSurfaceSlots::Usable(dev, index);
    if (surface == NULL)
        return 0;
    if (GuiSurfaceSlots::IsLost(surface)) {
        if (!GuiSurfaceSlots::RestoreLost(dev))
            return 0;
    }
    /* the tail (0x18C08384): lock the surface at index */
    uint32_t out = (uint32_t)index;
    uint32_t hr = GuiSurfaceSlots::Method<GuiSurfaceSlots::LockFn>(surface, 0x1C)(surface, lockArg, &out, 1);
    return hr == 0 ? out : 0;
}

/* 0x18C083F0: EndWriteToSurface (stdcall, ret 0x8: this, index). Unlocks the surface at index (slot +0x20, no arguments;
 * its result is not read). Returns TRUE when the surface exists and the rendering is not stopped. */
bool RebuiltGfxEngine::EndWriteToSurface(int index)
{
    GfxDevice *dev = GfxDevice::Current();
    GfxSurface *surface = GuiSurfaceSlots::Usable(dev, index);
    if (surface == NULL)
        return false;
    GuiSurfaceSlots::Method<GuiSurfaceSlots::NoArgFn>(surface, 0x20)(surface);
    return true;
}

/* 0x18C087E0: GetGuiSurfaceDC (stdcall, ret 0xC: this, index, HDC *). Restores the lost surfaces when the surface at
 * index is lost, then calls GetDC (slot +0x24, the HDC * argument). The result of GetDC is not read: the export returns
 * TRUE whenever it got this far (bug of the original kept). */
bool RebuiltGfxEngine::GetGuiSurfaceDC(int index, HDC *dc)
{
    GfxDevice *dev = GfxDevice::Current();
    GfxSurface *surface = GuiSurfaceSlots::Usable(dev, index);
    if (surface == NULL)
        return false;
    if (GuiSurfaceSlots::IsLost(surface)) {
        if (!GuiSurfaceSlots::RestoreLost(dev))
            return false;
    }
    /* the tail (0x18C08874): GetDC of the surface at index (the result is ignored) */
    GuiSurfaceSlots::Method<GuiSurfaceSlots::OneArgFn>(surface, 0x24)(surface, (uint32_t)(uintptr_t)dc);
    return true;
}

/* 0x18C088D0: ReleaseGuiSurfaceDC (stdcall, ret 0xC: this, index, HDC). Calls ReleaseDC (slot +0x28) of the surface at
 * index; returns TRUE when the HRESULT is 0 (sete). */
bool RebuiltGfxEngine::ReleaseGuiSurfaceDC(int index, HDC dc)
{
    GfxDevice *dev = GfxDevice::Current();
    GfxSurface *surface = GuiSurfaceSlots::Usable(dev, index);
    if (surface == NULL)
        return false;
    uint32_t hr = GuiSurfaceSlots::Method<GuiSurfaceSlots::OneArgFn>(surface, 0x28)(surface, (uint32_t)(uintptr_t)dc);
    return hr == 0;
}

/* 0x18C10720: SolidColorFillGuiSurface (stdcall, ret 0x14: this, index, r, g, b). Initializes its DDBLTFX once
 * (0x18C65E60, guard 0x18C65D60, exit stub 0x18C107F0), packs the colour bytes (555 when GfxMode == 1, global
 * 0x18C39024), and calls Slot10 (+0x10) of the surface at index with the DDBLTFX. A failed HRESULT is reported
 * as 'SetGuiSurfaceSolidColor' and the export returns FALSE. */
bool RebuiltGfxEngine::SolidColorFillGuiSurface(int index, uint32_t red, uint32_t green, uint32_t blue)
{
    GfxDevice *dev = GfxDevice::Current();
    GfxSurface *surface = GuiSurfaceSlots::At(dev, index);
    if (surface == NULL)
        return false;
    DdBltFx &fx = DdBltFx::GuiFill();
    fx.EnsureConstructed(DdBltFx::GuiFillGuard(), 0x18C107F0);
    fx.SetFillColor(red & 0xFF, green & 0xFF, blue & 0xFF, DeviceQueries::ColourClass() == 1);
    uint32_t hr = surface->vtable->Slot10(surface, (uint32_t)(uintptr_t)&fx);
    if (hr != 0) {
        ReportError(hr, "SetGuiSurfaceSolidColor");
        return false;
    }
    return true;
}

/* 0x18C10800: SolidColorFillGuiSurfaceRect (stdcall, ret 0x24: this, index, r, g, b, left, top, right, bottom). The same
 * as 0x18C10720 with its own DDBLTFX (0x18C65D68, guard 0x18C65EC8, exit stub 0x18C108F0), and with the fill
 * rectangle: slot +0x0C of the surface gets the four rectangle values and the DDBLTFX as the fifth argument
 * (the names left, top, right, bottom are guesses from the order of the arguments). */
bool RebuiltGfxEngine::SolidColorFillGuiSurfaceRect(int index, uint32_t red, uint32_t green, uint32_t blue, uint32_t left,
                                                    uint32_t top, uint32_t right, uint32_t bottom)
{
    GfxDevice *dev = GfxDevice::Current();
    GfxSurface *surface = GuiSurfaceSlots::At(dev, index);
    if (surface == NULL)
        return false;
    DdBltFx &fx = DdBltFx::GuiRectFill();
    fx.EnsureConstructed(DdBltFx::GuiRectFillGuard(), 0x18C108F0);
    fx.SetFillColor(red & 0xFF, green & 0xFF, blue & 0xFF, DeviceQueries::ColourClass() == 1);
    uint32_t hr = GuiSurfaceSlots::Method<GuiSurfaceSlots::FillRectFn>(surface, 0x0C)(surface, left, top, right, bottom, &fx);
    if (hr != 0) {
        ReportError(hr, "SetGuiSurfaceSolidColor");
        return false;
    }
    return true;
}

/* 0x18C05DB0: BlitFrameToDIB (stdcall, ret 0x8: this, dib). Calls 0x18C0F490 with the configuration's window
 * (0x18C38FD4) and dib, and returns its result. */
bool RebuiltGfxEngine::BlitFrameToDIB(uint32_t dib)
{
    return DeviceQueries::BlitFrameToDib(RenderConfig().hwnd, dib);
}

} /* namespace engine::gfxengine */

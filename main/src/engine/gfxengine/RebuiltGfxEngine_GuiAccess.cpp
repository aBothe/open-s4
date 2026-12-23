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
 *   BlitFrameToDIB                   0x18C05DB0  stdcall, ret 0x8 (this, dib)              calls 0x18C0F490 with the global
 *
 * The surface wrapper (GfxSurface) is called through its vtable slots, thiscall with the wrapper as ecx. The slots used:
 *   +0x04 Restore (no arguments, HRESULT)          +0x08 IsLost (no arguments, HRESULT)
 *   +0x0C fill of a rectangle with a colour block (left, top, right, bottom, block)
 *   +0x10 Slot10 (the colour block), +0x1C Lock-like (lockArg, &out, 1), +0x20 Unlock (no arguments)
 *   +0x24 GetDC (HDC *), +0x28 ReleaseDC (HDC). The slot names follow the IDirectDrawSurface7 methods (the callees are
 *   not rebuilt here; the slot names are guesses from the call sites).
 */
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

namespace {

/* DDERR_SURFACELOST: the HRESULT of IsLost for a lost surface */
constexpr uint32_t kDdErrSurfaceLost = 0x887601C2;

/* the number of GUI surfaces (the index check is 0 <= index < 0xE in every export) */
constexpr int kGuiSurfaceCount = 0xE;

/* the offset of the GUI surface array in the device object (GfxDevice.hpp keeps it in reserved110: 0x110 + 4 * index) */
constexpr uint32_t kGuiSurfaceArray = 0x110;

/* the surface wrapper calls (thiscall; the wrapper is the first argument, in ecx) */
typedef uint32_t(CC_THISCALL *SurfaceNoArgFn)(GfxSurface *self);
typedef uint32_t(CC_THISCALL *SurfaceOneArgFn)(GfxSurface *self, uint32_t a);
typedef uint32_t(CC_THISCALL *SurfaceLockFn)(GfxSurface *self, uint32_t lockArg, uint32_t *out, uint32_t flags);
typedef uint32_t(CC_THISCALL *SurfaceFillRectFn)(GfxSurface *self, uint32_t left, uint32_t top, uint32_t right,
                                                 uint32_t bottom, void *colour);

/* the vtable slot at byte offset 'offset' of the wrapper, as the function pointer type Fn */
template <typename Fn>
inline Fn SurfaceSlot(const GfxSurface *surface, uint32_t offset)
{
    return (Fn)(*(void *const *)((const uint8_t *)surface->vtable + offset));
}

inline uint32_t SurfaceIsLost(GfxSurface *surface) /* slot +0x08 */
{
    return SurfaceSlot<SurfaceNoArgFn>(surface, 0x08)(surface);
}

inline uint32_t SurfaceRestore(GfxSurface *surface) /* slot +0x04 */
{
    return SurfaceSlot<SurfaceNoArgFn>(surface, 0x04)(surface);
}

/* the GUI surface wrapper at index (0 <= index < 0xE; the caller checks the range and the device) */
inline GfxSurface *GuiSurfaceAt(GfxDevice *dev, int index)
{
    return reinterpret_cast<GfxSurface *const *>(reinterpret_cast<uint8_t *>(dev) + kGuiSurfaceArray)[index];
}

/* the original's error report and trace (the texts are the original's, at 0x18C38CBC and 0x18C38C80) */
inline void ReportRestoreError(uint32_t hr)
{
    ReportError(hr, "RestoreGuiSurface");
    /* the trace is at level 0 (GFX_TRACE in GfxEngineGlobals.hpp uses level 1) */
    ((GfxTraceFn)IAT_PTR(0x18C31000))(0, "GFX ENGINE: Problem with gui surfaces! Stop rendering...");
}

/* 0x18C03330, thiscall (ecx = the colour object), no stack arguments: zeroes the 0x64-byte object, dword +0 = 0x64 */
inline void ColourObjectCtor(void *obj)
{
    ((void(CC_THISCALL *)(void *))0x18C03330)(obj);
}

/* 0x18C03350, thiscall (ecx = the colour object), 4 stack arguments, ret 0x10: packs the three colour bytes and the
 * flag (the original reads the flag as a byte; it is the GfxMode == 1 test) into the object's dword at +0x50 */
inline void ColourObjectSet(void *obj, uint32_t r, uint32_t g, uint32_t b, bool modeOne)
{
    ((void(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t))0x18C03350)(obj, r, g, b, modeOne ? 1u : 0u);
}

/* 0x18C2FF3E, cdecl, one argument: registers a function for exit (the MSVCRT atexit of the original) */
inline void RegisterAtExit(uint32_t proc)
{
    ((int(CC_CDECL *)(void *))0x18C2FF3E)((void *)(uintptr_t)proc);
}

/* the two static colour objects of the solid fills, each with a guard byte (bit 0 = initialized) and an exit stub
 * that is an empty function in the original ('ret' at 0x18C107F0 and 0x18C108F0) */
inline void *ColourObjectA() { return (void *)(uintptr_t)0x18C65E60; }
inline void *ColourObjectB() { return (void *)(uintptr_t)0x18C65D68; }
inline uint8_t &ColourGuardA() { return GAME_VAR(uint8_t, 0x18C65D60); }
inline uint8_t &ColourGuardB() { return GAME_VAR(uint8_t, 0x18C65EC8); }

/* the one-time init of a colour object (the guard is set before the constructor runs, as in the original) */
void EnsureColourObject(void *obj, uint8_t &guard, uint32_t exitStub)
{
    uint8_t value = guard;
    if ((value & 1) != 0)
        return;
    guard = (uint8_t)(value | 1);
    ColourObjectCtor(obj);
    RegisterAtExit(exitStub);
}

/* the restore loop of BeginWriteToSurface (0x18C08342..0x18C08377) and GetGuiSurfaceDC (0x18C0882D..0x18C08867): every
 * lost GUI surface is restored; a failed Restore reports the error, traces it and stops the rendering (flag718 = 1).
 * On success the flag6FB of the device is set. Returns false on the failed restore. */
bool RestoreLostGuiSurfaces(GfxDevice *dev)
{
    for (int i = 0; i < kGuiSurfaceCount; ++i) {
        GfxSurface *surface = GuiSurfaceAt(dev, i);
        if (surface == NULL)
            continue;
        if (SurfaceIsLost(surface) != kDdErrSurfaceLost)
            continue;
        uint32_t hr = SurfaceRestore(surface);
        if (hr != 0) {
            ReportRestoreError(hr);
            dev->flag718 = 1;
            return false;
        }
    }
    dev->flag6FB = 1;
    return true;
}

/* the common checks of the exports that read the device and the index (BeginWriteToSurface, EndWriteToSurface,
 * GetGuiSurfaceDC, ReleaseGuiSurfaceDC): the device exists, the index is in range, the rendering is not stopped
 * (flag718 = 0) and the surface exists. Returns the surface, or NULL. */
GfxSurface *CheckedGuiSurface(GfxDevice *dev, int index)
{
    if (dev == NULL || index < 0 || index >= kGuiSurfaceCount)
        return NULL;
    if (dev->flag718 != 0)
        return NULL;
    return GuiSurfaceAt(dev, index);
}

/* the checks of the two solid fills: the same as above without the flag718 test (the original does not read it) */
GfxSurface *SolidFillSurface(GfxDevice *dev, int index)
{
    if (dev == NULL || index < 0 || index >= kGuiSurfaceCount)
        return NULL;
    return GuiSurfaceAt(dev, index);
}

} /* namespace */

/* 0x18C082F0: BeginWriteToSurface (stdcall, ret 0xC: this, index, lockArg). Restores the lost surfaces when the surface
 * at index is lost, then locks the surface with its Lock-like slot (+0x1C: lockArg, &out, flags 1). Returns the pointer
 * the lock wrote when the HRESULT is 0, else 0. The original's 'out' is the index argument's stack slot: the value
 * returned on a successful lock where the slot is not written is the index, which is kept here. */
uint32_t RebuiltGfxEngine::BeginWriteToSurface(int index, uint32_t lockArg)
{
    GfxDevice *dev = GfxDevice::Current();
    GfxSurface *surface = CheckedGuiSurface(dev, index);
    if (surface == NULL)
        return 0;
    if (SurfaceIsLost(surface) == kDdErrSurfaceLost) {
        if (!RestoreLostGuiSurfaces(dev))
            return 0;
    }
    /* the tail (0x18C08384): lock the surface at index */
    uint32_t out = (uint32_t)index;
    uint32_t hr = SurfaceSlot<SurfaceLockFn>(surface, 0x1C)(surface, lockArg, &out, 1);
    return hr == 0 ? out : 0;
}

/* 0x18C083F0: EndWriteToSurface (stdcall, ret 0x8: this, index). Unlocks the surface at index (slot +0x20, no arguments;
 * its result is not read). Returns TRUE when the surface exists and the rendering is not stopped. */
bool RebuiltGfxEngine::EndWriteToSurface(int index)
{
    GfxDevice *dev = GfxDevice::Current();
    GfxSurface *surface = CheckedGuiSurface(dev, index);
    if (surface == NULL)
        return false;
    SurfaceSlot<SurfaceNoArgFn>(surface, 0x20)(surface);
    return true;
}

/* 0x18C087E0: GetGuiSurfaceDC (stdcall, ret 0xC: this, index, HDC *). Restores the lost surfaces when the surface at
 * index is lost, then calls GetDC (slot +0x24, the HDC * argument). The result of GetDC is not read: the export returns
 * TRUE whenever it got this far (bug of the original kept). */
bool RebuiltGfxEngine::GetGuiSurfaceDC(int index, HDC *dc)
{
    GfxDevice *dev = GfxDevice::Current();
    GfxSurface *surface = CheckedGuiSurface(dev, index);
    if (surface == NULL)
        return false;
    if (SurfaceIsLost(surface) == kDdErrSurfaceLost) {
        if (!RestoreLostGuiSurfaces(dev))
            return false;
    }
    /* the tail (0x18C08874): GetDC of the surface at index (the result is ignored) */
    SurfaceSlot<SurfaceOneArgFn>(surface, 0x24)(surface, (uint32_t)(uintptr_t)dc);
    return true;
}

/* 0x18C088D0: ReleaseGuiSurfaceDC (stdcall, ret 0xC: this, index, HDC). Calls ReleaseDC (slot +0x28) of the surface at
 * index; returns TRUE when the HRESULT is 0 (sete). */
bool RebuiltGfxEngine::ReleaseGuiSurfaceDC(int index, HDC dc)
{
    GfxDevice *dev = GfxDevice::Current();
    GfxSurface *surface = CheckedGuiSurface(dev, index);
    if (surface == NULL)
        return false;
    uint32_t hr = SurfaceSlot<SurfaceOneArgFn>(surface, 0x28)(surface, (uint32_t)(uintptr_t)dc);
    return hr == 0;
}

/* 0x18C10720: SolidColorFillGuiSurface (stdcall, ret 0x14: this, index, r, g, b). Initializes the colour object A once
 * (0x18C65E60, guard 0x18C65D60, exit stub 0x18C107F0), packs the colour bytes (the flag is GfxMode == 1, global
 * 0x18C39024), and calls Slot10 (+0x10) of the surface at index with the colour object. A failed HRESULT is reported
 * as 'SetGuiSurfaceSolidColor' and the export returns FALSE. */
bool RebuiltGfxEngine::SolidColorFillGuiSurface(int index, uint32_t red, uint32_t green, uint32_t blue)
{
    GfxDevice *dev = GfxDevice::Current();
    GfxSurface *surface = SolidFillSurface(dev, index);
    if (surface == NULL)
        return false;
    void *colour = ColourObjectA();
    EnsureColourObject(colour, ColourGuardA(), 0x18C107F0);
    bool modeOne = GAME_VAR(int32_t, 0x18C39024) == 1;
    ColourObjectSet(colour, red & 0xFF, green & 0xFF, blue & 0xFF, modeOne);
    uint32_t hr = surface->vtable->Slot10(surface, (uint32_t)(uintptr_t)colour);
    if (hr != 0) {
        ReportError(hr, "SetGuiSurfaceSolidColor");
        return false;
    }
    return true;
}

/* 0x18C10800: SolidColorFillGuiSurfaceRect (stdcall, ret 0x24: this, index, r, g, b, left, top, right, bottom). The same
 * as 0x18C10720 with the colour object B (0x18C65D68, guard 0x18C65EC8, exit stub 0x18C108F0), and with the fill
 * rectangle: slot +0x0C of the surface gets the four rectangle values and the colour object as the fifth argument
 * (the names left, top, right, bottom are guesses from the order of the arguments). */
bool RebuiltGfxEngine::SolidColorFillGuiSurfaceRect(int index, uint32_t red, uint32_t green, uint32_t blue, uint32_t left,
                                                    uint32_t top, uint32_t right, uint32_t bottom)
{
    GfxDevice *dev = GfxDevice::Current();
    GfxSurface *surface = SolidFillSurface(dev, index);
    if (surface == NULL)
        return false;
    void *colour = ColourObjectB();
    EnsureColourObject(colour, ColourGuardB(), 0x18C108F0);
    bool modeOne = GAME_VAR(int32_t, 0x18C39024) == 1;
    ColourObjectSet(colour, red & 0xFF, green & 0xFF, blue & 0xFF, modeOne);
    uint32_t hr = SurfaceSlot<SurfaceFillRectFn>(surface, 0x0C)(surface, left, top, right, bottom, colour);
    if (hr != 0) {
        ReportError(hr, "SetGuiSurfaceSolidColor");
        return false;
    }
    return true;
}

/* 0x18C05DB0: BlitFrameToDIB (stdcall, ret 0x8: this, dib). Calls 0x18C0F490 (cdecl, two arguments: the global
 * 0x18C38FD4 and dib) and returns its result. The callee returns a byte (al); the export returns the same value
 * as a bool. */
bool RebuiltGfxEngine::BlitFrameToDIB(uint32_t dib)
{
    return ((bool(CC_CDECL *)(uint32_t, uint32_t))0x18C0F490)(GAME_VAR(uint32_t, 0x18C38FD4), dib);
}

} /* namespace engine::gfxengine */

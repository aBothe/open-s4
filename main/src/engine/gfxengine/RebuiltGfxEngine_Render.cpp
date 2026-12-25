/*
 * RebuiltGfxEngine_Render.cpp - the two render exports of IGfxEngine:
 *   RenderResource  0x18C15CD0  stdcall, ret 0x1C (this, p1, p2, p3, p4, p5, mode)
 *   RenderObject    0x18C15EF0  stdcall, ret 0x18 (this, p1, p2, info, scale, mode)
 *
 * Callees (all at their original addresses unless noted):
 *   0x18C06910  GetScreenOffsetsByMapIndices(x, y, &offX, &offY): rebuilt, called directly (stdcall, ret 0x10)
 *   0x18C0FC80  ReportError(hr, what): cdecl, GfxRuntime::ReportError
 *   0x18C08560  GfxGuiSurfaceTable::Draw(): rebuilt, called directly
 *   0x18C1D060, 0x18C160A0: the object draws, cdecl with four arguments (0xFF, x << 16, y << 16, info); the caller
 *               removes the arguments (RenderResource calls 0x18C1D060 twice and removes both with one add esp,0x20)
 *   wrapper vtable slot 0x1C: Lock(&pitch, &bits, 1) (the GfxSurface wrapper's InnerLock, thiscall)
 *   wrapper vtable slot 0x20: Unlock() (the GfxSurface wrapper's InnerUnlock, thiscall)
 *
 * Names of the globals are guesses from their use: the lock flags, the pitch and bits of the two lock pairs, the draw
 * origin of the current view (0x18C76720..0x18C7672C) and the view pointer at 0x18C76318 (view width / 24).
 * The info block of RenderResource is a local buffer; only the fields the code writes are set (the rest is zero here,
 * the original leaves the stack as it is).
 */

#include "engine/gfxengine/objectdraw/ObjectDrawSlot0.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot1.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/AccessoryIcons.hpp"
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxGuiSurfaceTable.hpp"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/GfxViewState.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"

namespace engine::gfxengine {
namespace {

/* the lock pairs (the pitch and the bits the wrapper's Lock writes) and the flags of the two calls */
inline uint8_t &ResourceLocked() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_engineCallbacks) + 0x34)); }  /* the render surface is locked for RenderResource */
inline uint8_t &ObjectLocked() { return GAME_VAR(uint8_t, (GFX_ADDR(S4R_engineCallbacks) + 0x35)); }    /* the render surface is locked for RenderObject */
inline uint32_t &ResourcePitch() { return GAME_VAR(uint32_t, GFX_ADDR(S4R_drawScratch)); }
inline uint32_t &ResourceBits() { return GAME_VAR(uint32_t, GFX_ADDR(S4R_resourceBits)); }
inline uint32_t &ObjectPitch() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_drawState) + 0xC)); }
inline uint32_t &ObjectBits() { return GAME_VAR(uint32_t, GFX_ADDR(S4R_objectCounts)); }

/* the draw origin of the current view, as the object draw reads it (guesses) */
inline uint32_t &DrawPitch() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0x4)); }
inline uint32_t &DrawBits() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0x8)); }       /* 0x18C76728 is the same value */
inline uint32_t &DrawBitsCopy() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0xC)); }
inline int32_t &DrawRowOffset() { return GAME_VAR(int32_t, GFX_ADDR(S4R_drawState)); }  /* 2 * 0x18C38FD8 */
inline uint32_t &DrawOrigin() { return GAME_VAR(uint32_t, (GFX_ADDR(S4R_surfaceState) + 0x10)); }

/* 0x18C76318 points to the view width / 24 of the current view */
inline int32_t &ViewWidthOver24() { return *reinterpret_cast<int32_t *>(static_cast<uintptr_t>(GfxViewState::TwentyFourthPointer())); }

/* the error texts of the four error reports (strings of the DLL) */
inline const char *ResourceLockError() { return "LockRenderSurfaceForResources"; }
inline const char *ResourceUnlockError() { return "UnlockRenderSurfaceForResources"; }
inline const char *ObjectLockError() { return "LockRenderSurfaceForEditor"; }
inline const char *ObjectUnlockError() { return "UnlockRenderSurfaceForEditor"; }

/* the software object draws of slots 1 and 0, with full shade */
inline void CallObjectDraw1(uint32_t x, uint32_t y, void *info)
{ objectdraw::ObjectDrawSlot1::Run(0xFF, x, y, reinterpret_cast<uint32_t>(info), 0, 0); }
inline void CallObjectDraw0(uint32_t x, uint32_t y, void *info)
{ objectdraw::ObjectDrawSlot0::Run(0xFF, x, y, reinterpret_cast<uint32_t>(info), 0, 0); }

/* the wrapper's vtable slots: 0x1C is Lock(pitch, bits, flags) and 0x20 is Unlock() (both thiscall) */
typedef uint32_t(CC_THISCALL *SurfaceLockFn)(GfxSurface *self, uint32_t *pitch, uint32_t *bits, uint32_t flags);
typedef uint32_t(CC_THISCALL *SurfaceUnlockFn)(GfxSurface *self);

uint32_t LockSurface(GfxSurface *surface, uint32_t *pitch, uint32_t *bits)
{
    void *const *slots = reinterpret_cast<void *const *>(surface->vtable);
    return ((SurfaceLockFn)slots[0x1C / 4])(surface, pitch, bits, 1);
}

uint32_t UnlockSurface(GfxSurface *surface)
{
    void *const *slots = reinterpret_cast<void *const *>(surface->vtable);
    return ((SurfaceUnlockFn)slots[0x20 / 4])(surface);
}

/* low dword of the 64-bit fistp of (int32 * float): fild, fmul, fistp qword, as the original's x87 code */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// Used by RenderResource (0x18C15CD0, first range) and RenderObject (0x18C15EF0, second range). The fistp qword of
// RenderResource truncates under 0x0C7F; RenderObject has none.
// Original 0x18C15CD0-0x18C15EF0, 149 instructions: range only, listing not repeated here.
// Original 0x18C15EF0-0x18C160A0, 136 instructions: range only, listing not repeated here.
int32_t LowDwordOfIntTimesFloat(int32_t value, float factor)
{
    int64_t product;
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[k]\n\t"
                     "fistpll %[p]\n\t"
                     : [p] "=m"(product)
                     : [v] "m"(value), [k] "m"(factor)
                     : "st", "memory");
    return static_cast<int32_t>(product);
}

/* low dword of the 64-bit fistp of (float * float): fld, fmul, fistp qword */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// Used by RenderResource (0x18C15CD0, first range) and RenderObject (0x18C15EF0, second range). The fistp qword of
// RenderResource truncates under 0x0C7F; RenderObject has none.
// Original 0x18C15CD0-0x18C15EF0, 149 instructions: range only, listing not repeated here.
// Original 0x18C15EF0-0x18C160A0, 136 instructions: range only, listing not repeated here.
int32_t LowDwordOfFloatTimesFloat(float value, float factor)
{
    int64_t product;
    __asm__ volatile("flds   %[v]\n\t"
                     "fmuls  %[k]\n\t"
                     "fistpll %[p]\n\t"
                     : [p] "=m"(product)
                     : [v] "m"(value), [k] "m"(factor)
                     : "st", "memory");
    return static_cast<int32_t>(product);
}

/* target = float(int32) * target, stored as a float: fild, fmul, fstp */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// Used by RenderResource (0x18C15CD0, first range) and RenderObject (0x18C15EF0, second range). The fistp qword of
// RenderResource truncates under 0x0C7F; RenderObject has none.
// Original 0x18C15CD0-0x18C15EF0, 149 instructions: range only, listing not repeated here.
// Original 0x18C15EF0-0x18C160A0, 136 instructions: range only, listing not repeated here.
void ScaleFloatByInt(float &target, int32_t factor)
{
    __asm__ volatile("fildl  %[k]\n\t"
                     "fmuls  %[t]\n\t"
                     "fstps  %[t]\n\t"
                     : [t] "+m"(target)
                     : [k] "m"(factor)
                     : "st", "memory");
}

/* target = target * factor, stored as a float: fld, fmul, fstp */
// Origin (inferred): compiler-generated from ordinary C++: frame-based x87 with stack temporaries (fild, fmul, fadd,
// fstp dword), globals read directly, no MMX, no pushal.
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// Used by RenderResource (0x18C15CD0, first range) and RenderObject (0x18C15EF0, second range). The fistp qword of
// RenderResource truncates under 0x0C7F; RenderObject has none.
// Original 0x18C15CD0-0x18C15EF0, 149 instructions: range only, listing not repeated here.
// Original 0x18C15EF0-0x18C160A0, 136 instructions: range only, listing not repeated here.
void ScaleFloatByFloat(float &target, float factor)
{
    __asm__ volatile("flds   %[t]\n\t"
                     "fmuls  %[k]\n\t"
                     "fstps  %[t]\n\t"
                     : [t] "+m"(target)
                     : [k] "m"(factor)
                     : "st", "memory");
}

/* the byte and dword fields of the info block, by their offsets */
template <typename T>
inline T &FieldAt(void *base, size_t offset)
{
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(base) + offset);
}

/* the info block of RenderResource, as the original lays it out: +0 and +4 are the two pointers, +0x16 a byte (zero),
 * +0x2CA a byte (one); the callee reads it as an SGfxObjectInfo */
constexpr size_t kResourceInfoSize = 0x2D0; /* the callees read past +0x2CA */

} // namespace

/* 0x18C15CD0 (stdcall, ret 0x1C): the resource draw. The mode is the last argument. */
bool RebuiltGfxEngine::RenderResource(int p1, int p2, void *p3, void *p4, void *p5, int mode)
{
    if (mode == 1) {
        if (ResourceLocked() != 0)
            return false;
        GfxSurface *surface = GfxDevice::Current()->finalRenderSurface;
        if (surface == NULL)
            return false;
        const uint32_t hr = LockSurface(surface, &ResourcePitch(), &ResourceBits());
        if (hr != 0) {
            ReportError(hr, ResourceLockError());
            return false;
        }
        ResourceLocked() = 1;
        return true;
    }
    if (mode == 2) {
        if (ResourceLocked() == 0)
            return false;
        GfxSurface *surface = GfxDevice::Current()->finalRenderSurface;
        const uint32_t hr = UnlockSurface(surface);
        if (hr != 0) {
            ReportError(hr, ResourceUnlockError());
            return false;
        }
        ResourceLocked() = 0;
        GfxGuiSurfaceTable::Draw(); /* 0x18C08560: its result is not used by the original */
        return true;
    }
    if (ResourceLocked() == 0)
        return false;

    /* the draw: the view pointer holds the scaled value of the resource's first word */
    int32_t &view = ViewWidthOver24();
    const int32_t oldView = view;
    view = LowDwordOfIntTimesFloat(oldView, ConstantC1());
    const uint32_t oldScaleBits = GfxViewState::TriangleScaleBits();
    ScaleFloatByFloat(CameraViewState::TriangleScale(), ConstantC1());

    const int32_t halfWidth2 = MapViewGeometry::RenderWidth() * 2;
    const int32_t rows = MapViewGeometry::RenderHeight() - 1;
    const uint32_t pitch = ResourcePitch();
    const uint32_t bits = ResourceBits();
    DrawPitch() = pitch;
    DrawBits() = bits;
    DrawBitsCopy() = bits;
    DrawRowOffset() = halfWidth2;
    DrawOrigin() = static_cast<uint32_t>(rows) * pitch + static_cast<uint32_t>(halfWidth2) + bits;

    /* the map position: offX starts as the scaled word, offY is not written by the original before the call (here 0;
     * when the call writes nothing, the original reads stack garbage) */
    int32_t offX = view;
    int32_t offY = 0;
    GetScreenOffsetsByMapIndices(p1, p2, offX, offY);

    /* the info block: +0 = p4, +4 = p3, +0x16 = 0, +0x2CA = 1 (the first draw) */
    uint8_t info[kResourceInfoSize] = {};
    FieldAt<uint32_t>(info, 0) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p4));
    FieldAt<uint32_t>(info, 4) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p3));
    FieldAt<uint8_t>(info, 0x16) = 0;
    FieldAt<uint8_t>(info, 0x2CA) = 1;
    CallObjectDraw1(static_cast<uint32_t>(offX) << 16, static_cast<uint32_t>(offY) << 16, info);

    /* the second draw: +0 = p5, +4 = the palette index, and the x offset less k */
    const int32_t k = LowDwordOfFloatTimesFloat(CameraViewState::TriangleScale(), ConstantC2());
    FieldAt<uint32_t>(info, 0) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p5));
    FieldAt<uint32_t>(info, 4) = AccessoryIcons::PaletteIndex();
    CallObjectDraw1(static_cast<uint32_t>(offX - k) << 16, static_cast<uint32_t>(offY) << 16, info);

    /* restore the view pointer's value and the triangle scale */
    ViewWidthOver24() = oldView;
    GfxViewState::TriangleScaleBits() = oldScaleBits;
    return true;
}

/* 0x18C15EF0 (stdcall, ret 0x18): the object draw. The mode is the last argument. */
bool RebuiltGfxEngine::RenderObject(int p1, int p2, SGfxObjectInfo *info, int scale, int mode)
{
    GfxDevice *device = GfxDevice::Current();
    if (device == NULL)
        return false;
    GfxSurface *surface = device->finalRenderSurface;
    if (surface == NULL)
        return false;
    if (mode == 1) {
        if (ObjectLocked() != 0)
            return false;
        const uint32_t hr = LockSurface(surface, &ObjectPitch(), &ObjectBits());
        if (hr != 0) {
            ReportError(hr, ObjectLockError());
            return false;
        }
        ObjectLocked() = 1;
        return true;
    }
    if (mode == 2) {
        if (ObjectLocked() == 0)
            return false;
        const uint32_t hr = UnlockSurface(surface);
        if (hr != 0) {
            ReportError(hr, ObjectUnlockError());
            return false;
        }
        ObjectLocked() = 0;
        GfxGuiSurfaceTable::Draw(); /* 0x18C08560 */
        return true;
    }
    if (ObjectLocked() == 0)
        return false;

    int32_t &view = ViewWidthOver24();
    const int32_t oldView = view;
    const uint32_t oldScaleBits = GfxViewState::TriangleScaleBits();
    /* the two offsets are the argument slots of scale and mode in the original: they start with those values */
    int32_t offX = scale;
    int32_t offY = mode;
    if (scale != 0x100) {
        const int32_t k = scale / 256;
        view = static_cast<int32_t>(static_cast<uint32_t>(k) * static_cast<uint32_t>(oldView));
        ScaleFloatByInt(CameraViewState::TriangleScale(), k);
    }

    const int32_t halfWidth2 = MapViewGeometry::RenderWidth() * 2;
    const int32_t rows = MapViewGeometry::RenderHeight() - 1;
    const uint32_t pitch = ObjectPitch();
    const uint32_t bits = ObjectBits();
    DrawPitch() = pitch;
    DrawBits() = bits;
    DrawBitsCopy() = bits;
    DrawRowOffset() = halfWidth2;
    DrawOrigin() = static_cast<uint32_t>(rows) * pitch + static_cast<uint32_t>(halfWidth2) + bits;

    GetScreenOffsetsByMapIndices(p1, p2, offX, offY);

    if (*reinterpret_cast<const uint32_t *>(info) == 0)
        return false; /* the original returns here without restoring the view and the scale */

    const uint8_t kind = *(reinterpret_cast<const uint8_t *>(info) + 0x2C8);
    if (kind == 1)
        CallObjectDraw0(static_cast<uint32_t>(offX) << 16, static_cast<uint32_t>(offY) << 16, info);
    else
        CallObjectDraw1(static_cast<uint32_t>(offX) << 16, static_cast<uint32_t>(offY) << 16, info);

    ViewWidthOver24() = oldView;
    GfxViewState::TriangleScaleBits() = oldScaleBits;
    return true;
}

/* hook entries (stdcall, this first) */
bool CC_STDCALL S4R_RebuiltGfxEngine_RenderResource(RebuiltGfxEngine *self, int p1, int p2, void *p3, void *p4, void *p5,
                                                    int mode)
{
    return self->RenderResource(p1, p2, p3, p4, p5, mode);
}

bool CC_STDCALL S4R_RebuiltGfxEngine_RenderObject(RebuiltGfxEngine *self, int p1, int p2, SGfxObjectInfo *info, int scale,
                                                  int mode)
{
    return self->RenderObject(p1, p2, info, scale, mode);
}

} /* namespace engine::gfxengine */

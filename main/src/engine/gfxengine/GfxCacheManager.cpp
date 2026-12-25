/*
 * GfxCacheManager.cpp - 0x18C034D0 (constructor) and the cache manager methods of the batch G1 (rebuilt):
 * 0x18C035A0, 0x18C035B0, 0x18C03740, 0x18C03D40, 0x18C03D60, 0x18C041D0, 0x18C04250, 0x18C042D0, 0x18C04330,
 * 0x18C04360 and 0x18C04310.
 *
 * COM calls go through the vtable of the surface (IDirectDrawSurface slots: 5 Blt, 25 Lock, 27 Restore, 32 Unlock);
 * the device call of CheckSurfaces is slot 0xAC of the render device (not identified).
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "s4.h"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/DdBltFx.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/GfxSurfaceDescPair.hpp"

namespace engine::gfxengine {

namespace {

/* DDBLT_WAIT-style flags of the Blt calls of 0x18C035B0 */
constexpr uint32_t kBltFlags = 0x600;
/* DDLOCK flags of the Lock calls of 0x18C041D0 and 0x18C04250 */
constexpr uint32_t kLockFlags = 0x21;

/* the game's addresses of the DDBLTFX blocks, the DDSURFACEDESC of Lock and its pitch and bits */
inline void *GameAddress(uintptr_t address) { return reinterpret_cast<void *>(address); }

/* IDirectDrawSurface::Blt (stdcall, slot 5): Blt(this, dst, NULL, NULL, flags, fx) */
inline uint32_t SurfaceBlt(void *surface, RECT *dst, void *fx)
{
    return ((uint32_t(CC_STDCALL *)(void *, RECT *, void *, void *, uint32_t, void *))(*(void ***)surface)[5])(
        surface, dst, NULL, NULL, kBltFlags, fx);
}

/* Blt, repeated while the surface is still drawing or busy (0x8876021C and 0x887601AE), as the original loops */
inline uint32_t SurfaceBltRetry(void *surface, RECT *dst, void *fx)
{
    uint32_t hr;
    do {
        hr = SurfaceBlt(surface, dst, fx);
    } while (hr == GfxCacheManager::kDdErrWasStillDrawing || hr == GfxCacheManager::kDdErrSurfaceBusy);
    return hr;
}

/* IDirectDrawSurface::Lock (stdcall, slot 25): Lock(this, NULL, desc, flags, NULL) */
inline uint32_t SurfaceLock(void *surface, void *desc, uint32_t flags)
{
    return ((uint32_t(CC_STDCALL *)(void *, void *, void *, uint32_t, void *))(*(void ***)surface)[25])(
        surface, NULL, desc, flags, NULL);
}

/* IDirectDrawSurface::Unlock (stdcall, slot 32): Unlock(this, NULL) */
inline uint32_t SurfaceUnlock(void *surface)
{
    return ((uint32_t(CC_STDCALL *)(void *, void *))(*(void ***)surface)[32])(surface, NULL);
}

/* IDirectDrawSurface::Restore (stdcall, slot 27): Restore(this) */
inline uint32_t SurfaceRestore(void *surface)
{
    return ((uint32_t(CC_STDCALL *)(void *))(*(void ***)surface)[27])(surface);
}

/* the device call of CheckSurfaces (stdcall, slot 0xAC, not identified): (device, surface4, &800, surface0, &808, 0) */
inline uint32_t DeviceCallAc(void *device, void *surface4, uint32_t *out800, void *surface0, uint32_t *out808)
{
    return ((uint32_t(CC_STDCALL *)(void *, void *, uint32_t *, void *, uint32_t *, uint32_t))(
        (*(void ***)device)[0xAC / 4]))(device, surface4, out800, surface0, out808, 0);
}

} /* namespace */

GfxCacheManager *GfxCacheManager::Construct(void *first, void *second, void *renderDevice)
{
    surface4 = first;
    device = renderDevice;
    surface0 = second;
    savedExtentY = 0x1FF;
    savedExtentX = 0x1FF;
    shelfY = 0;
    shelfX = 0;
    extentY = 0;
    extentX = 0;
    keyCount = 0;
    surface4Locked = 0;
    surface0Locked = 0;
    lockedSurface = 0;
    lockedPitch = 0;
    unknown80C = 0;
    handle808 = 0;
    handle800 = 0;
    unknown804 = 0;

    for (GfxCacheVertex &vertex : s_vertices) {
        vertex.diffuse = 0x00FFFFFF;
        vertex.z = 0.5f;
        vertex.rhw = 0.5f;
    }
    for (int i = 0; i < kCoordinateCount; i++)
        s_coordinates[i] = static_cast<float>(i) * (1.0f / 512.0f) + (1.0f / 1024.0f); /* exact in any precision */
    return this;
}

/* 0x18C035A0: the original returns the lock byte with the upper bits of the caller's eax; those are not kept here */
uint32_t GfxCacheManager::CloseSurface0()
{
    if (surface0Locked != 0)
        return surface0Locked;
    return UnlockSurface0();
}

/*
 * 0x18C035B0, ret 0x18. Blits up to four strips of entry `index` (its rectangle is x0, y0, x1, y1) from surface0:
 * the left strip (leftWidth), the right strip (rightWidth, taken from x1 inwards), the top strip (topHeight) and the
 * bottom strip (bottomHeight, from y1 inwards). A strip is blitted only when its size is not 0 and the previous blit
 * returned 0. Returns the last HRESULT (0 when nothing was blitted).
 */
uint32_t GfxCacheManager::BltStrips(int32_t index, int32_t topHeight, int32_t bottomHeight, int32_t leftWidth,
                                    int32_t rightWidth, uint8_t fxSet)
{
    uint32_t hr = 0;
    void *fx = fxSet != 0 ? &DdBltFx::FillB() : &DdBltFx::FillA();
    if (index >= static_cast<int32_t>(keyCount))
        return hr;

    const Rect16 &entry = rects[index];
    int32_t x0 = entry.x0;
    int32_t y0 = entry.y0;
    int32_t x1 = entry.x1;
    int32_t y1 = entry.y1;

    if (leftWidth != 0) {
        RECT dst = {x0, y0, x0 + leftWidth, y1};
        hr = SurfaceBltRetry(surface0, &dst, fx);
    }
    if (rightWidth != 0 && hr == 0) {
        RECT dst = {x1 - rightWidth, y0, x1, y1};
        hr = SurfaceBltRetry(surface0, &dst, fx);
    }
    if (topHeight != 0 && hr == 0) {
        RECT dst = {x0, y0, x1, y0 + topHeight};
        hr = SurfaceBltRetry(surface0, &dst, fx);
    }
    if (bottomHeight != 0 && hr == 0) {
        RECT dst = {x0, y1 - bottomHeight, x1, y1};
        hr = SurfaceBltRetry(surface0, &dst, fx);
    }
    return hr;
}

/*
 * 0x18C03740, ret 0x20. Adds an entry to the shelf layout: the entry goes to the right of the last one on the current
 * shelf, or starts a new shelf below the used area. Stores the position (outX, outY), the rectangle, the two floats,
 * the key and the flag at index keyCount, then counts it. Every early return gives the eax of the original (the low
 * byte is the bool result; the upper bits are those of the value the original had in eax at that point).
 */
uint32_t GfxCacheManager::AddEntry(float a1, float a2, int32_t width, int32_t height, uint32_t key, uint8_t flag,
                                   uint32_t *outX, uint32_t *outY)
{
    if (static_cast<int32_t>(keyCount) >= static_cast<int32_t>(kEntryCount))
        return keyCount & 0xFFFFFF00u;

    int32_t bottom = static_cast<int32_t>(shelfY) + height;
    if (bottom >= kTextureSize)
        return static_cast<uint32_t>(bottom) & 0xFFFFFF00u;

    if (static_cast<int32_t>(shelfX) + width >= kTextureSize) {
        /* a new shelf below the used area */
        int32_t newShelfY = static_cast<int32_t>(extentY);
        shelfX = 0;
        shelfY = static_cast<uint32_t>(newShelfY);
        bottom = newShelfY + height;
        if (bottom >= kTextureSize)
            return static_cast<uint32_t>(bottom) & 0xFFFFFF00u;
        if (width >= kTextureSize)
            return static_cast<uint32_t>(bottom) & 0xFFFFFF00u;
    }

    /* the entry at the current position */
    uint32_t left = shelfX;
    uint32_t top = shelfY;
    *outX = left;
    *outY = top;

    shelfX = left + static_cast<uint32_t>(width);
    int32_t maxX = static_cast<int32_t>(shelfX);
    if (static_cast<int32_t>(extentX) > maxX)
        maxX = static_cast<int32_t>(extentX);
    extentX = static_cast<uint32_t>(maxX);

    int32_t maxY = static_cast<int32_t>(shelfY) + height;
    if (static_cast<int32_t>(extentY) > maxY)
        maxY = static_cast<int32_t>(extentY);
    extentY = static_cast<uint32_t>(maxY);

    uint32_t n = keyCount;
    Rect16 &entry = rects[n];
    entry.x0 = static_cast<uint16_t>(left);
    entry.y0 = static_cast<uint16_t>(top);
    entry.x1 = static_cast<uint16_t>(left + static_cast<uint32_t>(width));
    entry.y1 = static_cast<uint16_t>(top + static_cast<uint32_t>(height));
    pairs[n].first = a1;
    pairs[n].second = a2;
    keys[n] = key;
    flags[n] = flag;

    keyCount = n + 1;
    return ((n + 1) & 0xFFFFFF00u) | 1u;
}

/* 0x18C03D40: the shelf layout and the entry count back to 0; returns 0 */
uint32_t GfxCacheManager::ClearEntries()
{
    shelfX = 0;
    shelfY = 0;
    extentX = 0;
    extentY = 0;
    keyCount = 0;
    return 0;
}

/*
 * 0x18C03D60, ret 4. Without entries it clears *outHr and returns outHr with its low byte cleared. Otherwise it
 * unlocks surface0 when locked (storing the result in *outHr), keeps the extents, and asks the device (slot 0xAC).
 * DDERR_SURFACELOST (0x887601C2) restores surface4 and clears the entries and returns 0. Any other result returns
 * that result with its low byte set to 1.
 */
uint32_t GfxCacheManager::CheckSurfaces(uint32_t *outHr)
{
    if (static_cast<int32_t>(keyCount) <= 0) {
        *outHr = 0;
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(outHr)) & 0xFFFFFF00u;
    }
    if (surface0Locked != 0)
        *outHr = UnlockSurface0();

    savedExtentY = extentY;
    savedExtentX = extentX;
    uint32_t hr = DeviceCallAc(device, surface4, &handle800, surface0, &handle808);
    *outHr = hr;
    if (hr != kDdErrSurfaceLost)
        return (hr & 0xFFFFFF00u) | 1u;

    SurfaceRestore(surface4);
    ClearEntries();
    return 0;
}

/*
 * 0x18C041D0, ret 8. Surface0 already locked: returns its pitch and bits. Otherwise it locks surface0 (Lock with
 * DDLOCK 0x21 on the global DDSURFACEDESC at 0x18C407A8); a failure is returned as it is, a success stores pitch
 * (desc.lPitch, offset 0x10) and bits (desc.lpSurface, offset 0x24) and returns 0.
 */
uint32_t GfxCacheManager::LockSurface0(uint32_t *pitch, uint32_t *surface)
{
    if (surface0Locked != 0) {
        *pitch = lockedPitch;
        *surface = lockedSurface;
        return 0;
    }
    uint32_t hr = SurfaceLock(surface0, GameAddress(GFX_ADDR(S4R_surfaceDescs)), kLockFlags);
    if (hr != 0)
        return hr;
    lockedPitch = GfxSurfaceDescPair::StaticDesc7().pitch;
    *pitch = lockedPitch;
    lockedSurface = GfxSurfaceDescPair::StaticDesc7().surface;
    *surface = lockedSurface;
    surface0Locked = 1;
    return 0;
}

/* 0x18C04250, ret 8: the same for surface4 */
uint32_t GfxCacheManager::LockSurface4(uint32_t *pitch, uint32_t *surface)
{
    if (surface4Locked != 0) {
        *pitch = lockedPitch;
        *surface = lockedSurface;
        return 0;
    }
    uint32_t hr = SurfaceLock(surface4, GameAddress(GFX_ADDR(S4R_surfaceDescs)), kLockFlags);
    if (hr != 0)
        return hr;
    lockedPitch = GfxSurfaceDescPair::StaticDesc7().pitch;
    *pitch = lockedPitch;
    lockedSurface = GfxSurfaceDescPair::StaticDesc7().surface;
    *surface = lockedSurface;
    surface4Locked = 1;
    return 0;
}

/* 0x18C042D0: unlocks surface0 when it is locked; returns the Unlock result, or 0 when it was not locked */
uint32_t GfxCacheManager::UnlockSurface0()
{
    if (surface0Locked == 0)
        return 0;
    uint32_t hr = SurfaceUnlock(surface0);
    surface0Locked = 0;
    return hr;
}

/* 0x18C04330: unlocks surface4 when it is locked; returns the Unlock result, or 0 when it was not locked */
uint32_t GfxCacheManager::UnlockSurface4()
{
    if (surface4Locked == 0)
        return 0;
    uint32_t hr = SurfaceUnlock(surface4);
    surface4Locked = 0;
    return hr;
}

/*
 * 0x18C04360, ret 4. Index of `key` in the keys at kKeyTableOffset (keyCount of them), or -1. The keys lie past the
 * 0x824 bytes of this struct: the table belongs to a larger object of the same family (the 0x9A4-byte PictureManager),
 * so it is read as raw bytes here.
 */
uint32_t GfxCacheManager::FindKey(uint32_t key)
{
    if (key == 0xFFFFFFFFu)
        return 0xFFFFFFFFu;
    int32_t count = static_cast<int32_t>(keyCount);
    if (count <= 0)
        return 0xFFFFFFFFu;
    const uint32_t *table = reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(this) + kKeyTableOffset);
    uint32_t index = 0;
    do {
        if (table[index] == key)
            return index;
        index++;
    } while (static_cast<int32_t>(index) < count);
    return 0xFFFFFFFFu;
}

/*
 * 0x18C04310 (no arguments). The product of two floats, converted by fistp (the current control word truncates), is stored in
 * the global at 0x18C3FF98 (just before the coordinate table); eax is its low dword. Guess: the texture size scale.
 */
// Origin (inferred): compiler-generated: a few x87 operations on stack arguments and globals, plain ret (no MMX, no
// pushal).
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// The product of the constant at 0x18C3319C and 0x18C31138 goes through fistp qword into 0x18C3FF98.
// Original 0x18C04310-0x18C04330, 8 instructions:
//   18C04310  sub esp, 8
//   18C04313  fld dword ptr [0x18c3319c]           ; x87: float move
//   18C04319  fmul dword ptr [0x18c31138]          ; x87: arithmetic
//   18C0431F  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C04323  mov eax, dword ptr [esp]
//   18C04327  mov dword ptr [0x18c3ff98], eax
//   18C0432C  add esp, 8
//   18C0432F  ret
uint32_t GfxCacheManager::UpdateTextureScale()
{
    int64_t rounded;   /* fld, fmul, fistp: converted with the current FPU rounding mode, as the original */
    __asm__ volatile("flds %[a]\n\t"
                     "fmuls %[b]\n\t"
                     "fistpll %[r]"
                     : [r] "=m"(rounded)
                     : [a] "m"(TextureScaleConstant()), [b] "m"(MapViewGeometry::ScaleBase())
                     : "st");
    uint32_t eax = static_cast<uint32_t>(rounded);
    TextureScaleResult() = eax;
    return eax;
}

GfxCacheManager *CC_THISCALL S4R_GfxCacheManager_Construct(GfxCacheManager *self, void *first, void *second,
                                                           void *renderDevice)
{
    return self->Construct(first, second, renderDevice);
}

uint32_t CC_THISCALL S4R_GfxCacheManager_CloseSurface0(GfxCacheManager *self) { return self->CloseSurface0(); }

uint32_t CC_THISCALL S4R_GfxCacheManager_BltStrips(GfxCacheManager *self, int32_t index, int32_t topHeight,
                                                   int32_t bottomHeight, int32_t leftWidth, int32_t rightWidth,
                                                   uint8_t fxSet)
{
    return self->BltStrips(index, topHeight, bottomHeight, leftWidth, rightWidth, fxSet);
}

uint32_t CC_THISCALL S4R_GfxCacheManager_AddEntry(GfxCacheManager *self, float a1, float a2, int32_t width,
                                                  int32_t height, uint32_t key, uint8_t flag, uint32_t *outX,
                                                  uint32_t *outY)
{
    return self->AddEntry(a1, a2, width, height, key, flag, outX, outY);
}

uint32_t CC_THISCALL S4R_GfxCacheManager_ClearEntries(GfxCacheManager *self) { return self->ClearEntries(); }

uint32_t CC_THISCALL S4R_GfxCacheManager_CheckSurfaces(GfxCacheManager *self, uint32_t *outHr)
{
    return self->CheckSurfaces(outHr);
}

uint32_t CC_THISCALL S4R_GfxCacheManager_LockSurface0(GfxCacheManager *self, uint32_t *pitch, uint32_t *surface)
{
    return self->LockSurface0(pitch, surface);
}

uint32_t CC_THISCALL S4R_GfxCacheManager_LockSurface4(GfxCacheManager *self, uint32_t *pitch, uint32_t *surface)
{
    return self->LockSurface4(pitch, surface);
}

uint32_t CC_THISCALL S4R_GfxCacheManager_UnlockSurface0(GfxCacheManager *self) { return self->UnlockSurface0(); }

uint32_t CC_THISCALL S4R_GfxCacheManager_UnlockSurface4(GfxCacheManager *self) { return self->UnlockSurface4(); }

uint32_t CC_THISCALL S4R_GfxCacheManager_FindKey(GfxCacheManager *self, uint32_t key) { return self->FindKey(key); }

uint32_t CC_CDECL S4R_GfxCacheManager_UpdateTextureScale() { return GfxCacheManager::UpdateTextureScale(); }

} // namespace engine::gfxengine

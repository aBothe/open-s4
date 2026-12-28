/*
 * GfxSurface.cpp - the methods of the surface wrapper that forward to the inner IDirectDrawSurface7 (0x18C04C00 to
 * 0x18C04EE0). The inner object is at +0x08 of the wrapper; each call goes through its vtable (COM: stdcall, the object
 * as the first argument). The static DDSURFACEDESC2 at 0x18C40824 is the one GetSurfaceDesc and Lock fill.
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "s4.h"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/DdBltFx.hpp"
#include "engine/gfxengine/GfxSurfaceDescPair.hpp"

namespace engine::gfxengine {

namespace {

constexpr uint32_t kDdErrWasStillDrawing = 0x8876021Cu; /* DDERR_WASSTILLDRAWING: the call is repeated */
constexpr uint32_t kDdErrSurfaceBusy = 0x887601AEu;     /* DDERR_SURFACEBUSY: the call is repeated */
constexpr uint32_t kBltFillFlags = 0x600;               /* the flags of the solid fills (Blt) */
constexpr uint32_t kLockFlags = 0x21;                   /* DDLOCK_WAIT | DDLOCK_SURFACEMEMORYPTR */
constexpr uint32_t kDdPixelFormatSize = 0x20;           /* dwSize of a DDPIXELFORMAT */
constexpr uint32_t kGreen555Mask = 0x3E0;               /* the green mask of a 555 pixel format */
const uintptr_t kStaticSurfaceDesc = (GFX_ADDR(S4R_surfaceDescs) + 0x7C);    /* the DDSURFACEDESC2 of GetSurfaceDesc and Lock */
const uintptr_t kStaticFillDdBltFx = GFX_ADDR(S4R_staticFill);    /* the DDBLTFX used when a fill has none */

/* the width and the height of the static DDSURFACEDESC2 (dwWidth at +0x0C, dwHeight at +0x08) */
int32_t &StaticSurfaceWidth() { return GAME_VAR(int32_t, kStaticSurfaceDesc + 0x0C); }
int32_t &StaticSurfaceHeight() { return GAME_VAR(int32_t, kStaticSurfaceDesc + 0x08); }

/* the vtable slot of the inner surface at the byte offset (COM: the first dword of the object is its vtable) */
void *InnerSlot(const GfxSurface *s, uint32_t offset)
{
    void *const *vtable = *reinterpret_cast<void *const *const *>(s->inner);
    return vtable[offset / 4];
}

/* the original repeats a call while it returns one of the two busy codes */
bool IsBusy(uint32_t hr)
{
    return hr == kDdErrWasStillDrawing || hr == kDdErrSurfaceBusy;
}

/* 0x18C03410 (DdBltFx::SetFillColor4444): thiscall, four ints, ret 0x10: packs them into the fill colour of the DDBLTFX */
uint32_t PackFillColour(uintptr_t fx, int32_t a, int32_t b, int32_t c, int32_t d)
{
    return reinterpret_cast<DdBltFx *>(fx)->SetFillColor4444(a, b, c, d);
}

} /* namespace */

uint32_t GfxSurface::InnerSetClipper(void *clipper)
{
    return ((uint32_t(CC_STDCALL *)(void *, void *))InnerSlot(this, 0x70))(inner, clipper);
}

uint32_t GfxSurface::InnerSetColorKey(uint32_t flags, void *colourKey)
{
    return ((uint32_t(CC_STDCALL *)(void *, uint32_t, void *))InnerSlot(this, 0x74))(inner, flags, colourKey);
}

uint32_t GfxSurface::InitSolidFills(uint8_t *is555)
{
    uint32_t format[8] = {0}; /* DDPIXELFORMAT: dwSize, dwFlags, dwFourCC, dwRGBBitCount, masks */
    format[0] = kDdPixelFormatSize;
    const uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))InnerSlot(this, 0x54))(inner, format);

    const uint8_t flag = (format[0x14 / 4] == kGreen555Mask) ? 1 : 0;
    *is555 = flag;
    DdBltFx::StaticFill().SetFillColor(0, 0, 0, flag);
    PackFillColour(reinterpret_cast<uintptr_t>(&DdBltFx::FillA()), 0, 0, 0, 0);
    PackFillColour(reinterpret_cast<uintptr_t>(&DdBltFx::FillB()), 0, 0xFF, 0, 0xFF);
    return hr;
}

void *GfxSurface::InnerBackBuffer()
{
    const uint32_t kDdsCapsBackBuffer = 0x4; /* DDSCAPS_BACKBUFFER */
    void *backBuffer = NULL;
    uint32_t caps = kDdsCapsBackBuffer;
    const uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *))InnerSlot(this, 0x30))(inner, &caps,
                                                                                           &backBuffer);
    return hr == 0 ? backBuffer : NULL;
}

uint32_t GfxSurface::InnerGetRgbBitCount(uint32_t *out)
{
    uint32_t format[8] = {0};
    format[0] = kDdPixelFormatSize;
    const uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))InnerSlot(this, 0x54))(inner, format);
    *out = format[0x0C / 4]; /* dwRGBBitCount */
    return hr;
}

uint32_t GfxSurface::InnerGetSize(int32_t *width, int32_t *height)
{
    const uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))InnerSlot(this, 0x58))(
        inner, reinterpret_cast<void *>(kStaticSurfaceDesc));
    *width = StaticSurfaceWidth();
    *height = StaticSurfaceHeight();
    return hr;
}

uint32_t GfxSurface::FillSurface(void *fx)
{
    void *const drawFx = (fx != NULL) ? fx : reinterpret_cast<void *>(kStaticFillDdBltFx);
    uint32_t hr;
    do {
        hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, void *, uint32_t, void *))InnerSlot(this, 0x14))(
            inner, NULL, NULL, NULL, kBltFillFlags, drawFx);
    } while (IsBusy(hr));
    return hr;
}

uint32_t GfxSurface::FillRect(int32_t left, int32_t top, int32_t right, int32_t bottom, void *fx)
{
    RECT rect;
    rect.left = left;
    rect.top = top;
    rect.right = right;
    rect.bottom = bottom;
    void *const drawFx = (fx != NULL) ? fx : reinterpret_cast<void *>(kStaticFillDdBltFx);
    uint32_t hr;
    do {
        hr = ((uint32_t(CC_STDCALL *)(void *, RECT *, void *, void *, uint32_t, void *))InnerSlot(this, 0x14))(
            inner, &rect, NULL, NULL, kBltFillFlags, drawFx);
    } while (IsBusy(hr));
    return hr;
}

uint32_t GfxSurface::InnerGetDC(HDC *dc)
{
    uint32_t hr;
    do {
        hr = ((uint32_t(CC_STDCALL *)(void *, HDC *))InnerSlot(this, 0x44))(inner, dc);
    } while (IsBusy(hr));
    return hr;
}

uint32_t GfxSurface::InnerReleaseDC(HDC dc)
{
    return ((uint32_t(CC_STDCALL *)(void *, HDC))InnerSlot(this, 0x68))(inner, dc);
}

uint32_t GfxSurface::InnerLock(uint32_t *pitch, uint32_t *bits)
{
    uint32_t hr;
    do {
        hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, uint32_t, void *))InnerSlot(this, 0x64))(
            inner, NULL, reinterpret_cast<void *>(kStaticSurfaceDesc), kLockFlags, NULL);
    } while (IsBusy(hr));
    *pitch = GfxSurfaceDescPair::StaticSurfaceDesc().pitch;
    *bits = GfxSurfaceDescPair::StaticSurfaceDesc().surface;
    return hr;
}

uint32_t GfxSurface::InnerUnlock()
{
    return ((uint32_t(CC_STDCALL *)(void *, void *))InnerSlot(this, 0x80))(inner, NULL);
}

uint32_t GfxSurface::InnerIsLost()
{
    return ((uint32_t(CC_STDCALL *)(void *))InnerSlot(this, 0x60))(inner);
}

uint32_t GfxSurface::InnerRestore()
{
    return ((uint32_t(CC_STDCALL *)(void *))InnerSlot(this, 0x6C))(inner);
}

uint32_t GfxSurface::InnerRelease()
{
    if (inner == NULL)
        return 0;
    return ((uint32_t(CC_STDCALL *)(void *))InnerSlot(this, 0x08))(inner);
}

uint32_t CC_THISCALL S4R_GfxSurface_InnerSetClipper(GfxSurface *self, void *clipper)
{
    return self->InnerSetClipper(clipper);
}

uint32_t CC_THISCALL S4R_GfxSurface_InnerSetColorKey(GfxSurface *self, uint32_t flags, void *colourKey)
{
    return self->InnerSetColorKey(flags, colourKey);
}

uint32_t CC_THISCALL S4R_GfxSurface_InitSolidFills(GfxSurface *self, uint8_t *is555)
{
    return self->InitSolidFills(is555);
}

void *CC_THISCALL S4R_GfxSurface_InnerBackBuffer(GfxSurface *self)
{
    return self->InnerBackBuffer();
}

uint32_t CC_THISCALL S4R_GfxSurface_InnerGetRgbBitCount(GfxSurface *self, uint32_t *out)
{
    return self->InnerGetRgbBitCount(out);
}

uint32_t CC_THISCALL S4R_GfxSurface_InnerGetSize(GfxSurface *self, int32_t *width, int32_t *height)
{
    return self->InnerGetSize(width, height);
}

uint32_t CC_THISCALL S4R_GfxSurface_FillSurface(GfxSurface *self, void *fx)
{
    return self->FillSurface(fx);
}

uint32_t CC_THISCALL S4R_GfxSurface_FillRect(GfxSurface *self, int32_t left, int32_t top, int32_t right,
                                             int32_t bottom, void *fx)
{
    return self->FillRect(left, top, right, bottom, fx);
}

uint32_t CC_THISCALL S4R_GfxSurface_InnerGetDC(GfxSurface *self, HDC *dc)
{
    return self->InnerGetDC(dc);
}

uint32_t CC_THISCALL S4R_GfxSurface_InnerReleaseDC(GfxSurface *self, HDC dc)
{
    return self->InnerReleaseDC(dc);
}

uint32_t CC_THISCALL S4R_GfxSurface_InnerLock(GfxSurface *self, uint32_t *pitch, uint32_t *bits, uint32_t /*unused: ret 0xC */)
{
    return self->InnerLock(pitch, bits);
}

uint32_t CC_THISCALL S4R_GfxSurface_InnerUnlock(GfxSurface *self)
{
    return self->InnerUnlock();
}

uint32_t CC_THISCALL S4R_GfxSurface_InnerIsLost(GfxSurface *self)
{
    return self->InnerIsLost();
}

uint32_t CC_THISCALL S4R_GfxSurface_InnerRestore(GfxSurface *self)
{
    return self->InnerRestore();
}

uint32_t CC_THISCALL S4R_GfxSurface_InnerRelease(GfxSurface *self)
{
    return self->InnerRelease();
}

} // namespace engine::gfxengine

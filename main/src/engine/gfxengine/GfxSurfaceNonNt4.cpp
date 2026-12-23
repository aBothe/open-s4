/*
 * GfxSurfaceNonNt4.cpp - the surface wrapper methods of vtable 0x18C331C0 (see GfxSurfaceNonNt4.hpp). Every body follows
 * the original's disassembly; the COM calls are stdcall (the object is the first stack argument) and go through the
 * inner object's vtable by byte offset. The return values are the ones the original leaves in eax.
 *
 * Notes on the original, kept as they are:
 * - the busy codes 0x8876021C and 0x887601AE are repeated by the Blt, GetDC and fill loops (the names are those of
 *   GfxSurface.cpp, not verified here);
 * - GetPixelFormat passes (eax & ~0xFF) | is555 to the packer 0x18C03350 (sete only writes al);
 * - the descriptors are the static DDSURFACEDESC of the non-NT4 path at 0x18C407A8 (GetSize, Lock) and the NT4 one at
 *   0x18C40824 (CreateSurface, written in the NT4 path only).
 */
#include "s4.h"
#include "engine/gfxengine/GfxSurfaceNonNt4.hpp"

namespace engine::gfxengine {

namespace {

constexpr uint32_t kDdErrWasStillDrawing = 0x8876021Cu;
constexpr uint32_t kDdErrSurfaceBusy = 0x887601AEu;
constexpr uint32_t kBltAsyncColorFill = 0x600;
constexpr uintptr_t kFillFx = 0x18C40890;          /* the DDBLTFX used when a fill has none */
constexpr uintptr_t kDescNonNt4 = 0x18C407A8;      /* the DDSURFACEDESC2 of GetSize and Lock */
constexpr uintptr_t kDescNt4 = 0x18C40824;         /* the DDSURFACEDESC2 of the NT4 CreateSurface */
constexpr uintptr_t kFillPacker555 = 0x18C03350;   /* DdBltFx::SetFillColor (thiscall, ret 0x10), not rebuilt here */
constexpr uintptr_t kFillPacker4444 = 0x18C03410;  /* DdBltFx::SetFillColor4444 (thiscall, ret 0x10) */
constexpr uintptr_t kFillDdBltFxA = 0x18C3B730;
constexpr uintptr_t kFillDdBltFxB = 0x18C3B6C8;

/* DDSURFACEDESC2 offsets */
constexpr uintptr_t kDescFlags = 0x04;
constexpr uintptr_t kDescHeight = 0x08;
constexpr uintptr_t kDescWidth = 0x0C;
constexpr uintptr_t kDescPitch = 0x10;
constexpr uintptr_t kDescBackBuffers = 0x14;
constexpr uintptr_t kDescSurface = 0x24;
constexpr uintptr_t kDescPfFlags = 0x4C;
constexpr uintptr_t kDescPfFourCC = 0x50;
constexpr uintptr_t kDescPfBitCount = 0x54;
constexpr uintptr_t kDescPfRMask = 0x58;
constexpr uintptr_t kDescPfGMask = 0x5C;
constexpr uintptr_t kDescPfBMask = 0x60;
constexpr uintptr_t kDescPfAMask = 0x64;
constexpr uintptr_t kDescCaps = 0x68;

constexpr uint32_t kDdsdCaps = 0x1;
constexpr uint32_t kDdpfRgb = 0x40;
constexpr uint32_t kDdpfAlphaPixels = 0x1;
constexpr uint32_t kDdscapsPrimary = 0x200;
constexpr uint32_t kDdscapsOffscreenPlain = 0x40;
constexpr uint32_t kDdscapsTexture = 0x1000;
constexpr uint32_t kDdscaps3DDevice = 0x2000;
constexpr uint32_t kDdscapsSystemMemory = 0x800;
constexpr uint32_t kDdscapsVideoMemory = 0x4000;
constexpr uint32_t kDdscapsBackBuffer = 0x4;

/* DDSCAPS2 as GetAttachedSurface takes it */
struct DdsCaps2 {
    uint32_t dwCaps;
    uint32_t dwCaps2;
    uint32_t dwCaps3;
    uint32_t dwCaps4;
};

/* the COM slot of the object at the byte offset of its vtable (stdcall methods) */
void *Slot(const void *obj, uintptr_t offset)
{
    void **vtable = *(void ***)obj;
    return vtable[offset / 4];
}

bool IsBusy(uint32_t hr)
{
    return hr == kDdErrWasStillDrawing || hr == kDdErrSurfaceBusy;
}

} /* namespace */

GfxSurfaceNonNt4 *GfxSurfaceNonNt4::Construct(GfxSurfaceNonNt4 *self)
{
    self->vtable = reinterpret_cast<const void *>(kVtableNonNt4);
    self->wrapped8 = NULL;
    self->surface4 = NULL;
    self->flag = 0;
    return self;
}

GfxSurfaceNonNt4 *GfxSurfaceNonNt4::ConstructNt4(GfxSurfaceNonNt4 *self)
{
    self->vtable = reinterpret_cast<const void *>(kVtableNt4);
    self->wrapped8 = NULL;
    self->flag = 0;
    return self;
}

uint8_t GfxSurfaceNonNt4::GetFlag(GfxSurfaceNonNt4 *self)
{
    return self->flag;
}

uint8_t GfxSurfaceNonNt4::GetFlagSecond(GfxSurfaceNonNt4 *self)
{
    return self->flag;
}

uint32_t GfxSurfaceNonNt4::FlipWait(GfxSurfaceNonNt4 *self)
{
    void *s = self->surface4;
    return ((uint32_t(CC_STDCALL *)(void *, void *, uint32_t))Slot(s, 0x2C))(s, NULL, 1);
}

uint32_t GfxSurfaceNonNt4::FlipWaitWrapped(GfxSurfaceNonNt4 *self)
{
    void *s = self->wrapped8;
    return ((uint32_t(CC_STDCALL *)(void *, void *, uint32_t))Slot(s, 0x2C))(s, NULL, 1);
}

uint32_t GfxSurfaceNonNt4::Blit(GfxSurfaceNonNt4 *self, void *dest, GfxSurfaceNonNt4 *source, void *srcRect,
                                uint32_t flags, void *fx)
{
    for (;;) {
        void *s = self->surface4;
        uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, void *, uint32_t, void *))Slot(s, 0x14))(
            s, dest, source->surface4, srcRect, flags, fx);
        if (!IsBusy(hr))
            return hr;
    }
}

uint32_t GfxSurfaceNonNt4::BlitWrapped(GfxSurfaceNonNt4 *self, void *dest, GfxSurfaceNonNt4 *source, void *srcRect,
                                       uint32_t flags, void *fx)
{
    for (;;) {
        void *s = self->wrapped8;
        uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, void *, uint32_t, void *))Slot(s, 0x14))(
            s, dest, source->wrapped8, srcRect, flags, fx);
        if (!IsBusy(hr))
            return hr;
    }
}

void *GfxSurfaceNonNt4::GetSurface4(GfxSurfaceNonNt4 *self)
{
    return self->surface4;
}

void *GfxSurfaceNonNt4::SetSurface4(GfxSurfaceNonNt4 *self, void *surface)
{
    self->flag = 1;
    self->surface4 = surface;
    return surface;
}

void *GfxSurfaceNonNt4::GetBackBuffer(GfxSurfaceNonNt4 *self)
{
    DdsCaps2 caps = {kDdscapsBackBuffer, 0, 0, 0};
    void *backBuffer = NULL;
    void *s = self->surface4;
    uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, DdsCaps2 *, void **))Slot(s, 0x30))(s, &caps, &backBuffer);
    return hr == 0 ? backBuffer : NULL;
}

uint32_t GfxSurfaceNonNt4::SetClipper(GfxSurfaceNonNt4 *self, void *clipper)
{
    void *s = self->surface4;
    return ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x70))(s, clipper);
}

uint32_t GfxSurfaceNonNt4::SetColorKey(GfxSurfaceNonNt4 *self, uint32_t flags, void *key)
{
    void *s = self->surface4;
    return ((uint32_t(CC_STDCALL *)(void *, uint32_t, void *))Slot(s, 0x74))(s, flags, key);
}

uint32_t GfxSurfaceNonNt4::GetPixelFormat(GfxSurfaceNonNt4 *self, uint8_t *is555)
{
    uint32_t pf[8] = {0};
    pf[0] = 0x20; /* dwSize of a DDPIXELFORMAT */
    void *s = self->surface4;
    uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x54))(s, pf);
    /* the green mask (pf +0x14) of a 555 format is 0x3E0 */
    uint32_t eax = (hr & 0xFFFFFF00u) | (pf[5] == 0x3E0 ? 1u : 0u);
    *is555 = (uint8_t)eax;
    ((uint32_t(CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t))kFillPacker555)(
        reinterpret_cast<void *>(kFillFx), 0, 0, 0, (int32_t)eax);
    ((uint32_t(CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t))kFillPacker4444)(
        reinterpret_cast<void *>(kFillDdBltFxA), 0, 0, 0, 0);
    ((uint32_t(CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t))kFillPacker4444)(
        reinterpret_cast<void *>(kFillDdBltFxB), 0, 0xFF, 0, 0xFF);
    return hr;
}

uint32_t GfxSurfaceNonNt4::GetBitDepth(GfxSurfaceNonNt4 *self, uint32_t *bits)
{
    uint32_t pf[8] = {0};
    pf[0] = 0x20;
    void *s = self->surface4;
    uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x54))(s, pf);
    *bits = pf[3]; /* dwRGBBitCount */
    return hr;
}

uint32_t GfxSurfaceNonNt4::GetSize(GfxSurfaceNonNt4 *self, uint32_t *width, uint32_t *height)
{
    void *s = self->surface4;
    uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x58))(s, (void *)kDescNonNt4);
    *width = GAME_VAR(uint32_t, kDescNonNt4 + kDescWidth);
    *height = GAME_VAR(uint32_t, kDescNonNt4 + kDescHeight);
    return hr;
}

uint32_t GfxSurfaceNonNt4::ColorFill(GfxSurfaceNonNt4 *self, void *fx)
{
    void *bltFx = fx != NULL ? fx : (void *)kFillFx;
    for (;;) {
        void *s = self->surface4;
        uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, void *, uint32_t, void *))Slot(s, 0x14))(
            s, NULL, NULL, NULL, kBltAsyncColorFill, bltFx);
        if (!IsBusy(hr))
            return hr;
    }
}

uint32_t GfxSurfaceNonNt4::FillRect(GfxSurfaceNonNt4 *self, int32_t left, int32_t top, int32_t right, int32_t bottom,
                                    void *fx)
{
    RECT rect = {left, top, right, bottom};
    void *bltFx = fx != NULL ? fx : (void *)kFillFx;
    for (;;) {
        void *s = self->surface4;
        uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, void *, uint32_t, void *))Slot(s, 0x14))(
            s, &rect, NULL, NULL, kBltAsyncColorFill, bltFx);
        if (!IsBusy(hr))
            return hr;
    }
}

uint32_t GfxSurfaceNonNt4::GetDC(GfxSurfaceNonNt4 *self, void *hdc)
{
    for (;;) {
        void *s = self->surface4;
        uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x44))(s, hdc);
        if (!IsBusy(hr))
            return hr;
    }
}

uint32_t GfxSurfaceNonNt4::ReleaseDC(GfxSurfaceNonNt4 *self, void *hdc)
{
    void *s = self->surface4;
    return ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x68))(s, hdc);
}

uint32_t GfxSurfaceNonNt4::Lock(GfxSurfaceNonNt4 *self, uint32_t *pitch, void **bits, uint32_t unused)
{
    (void)unused; /* the original does not read its third argument */
    uint32_t hr;
    for (;;) {
        void *s = self->surface4;
        hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, uint32_t, void *))Slot(s, 0x64))(
            s, NULL, (void *)kDescNonNt4, 1 /* DDLOCK_WAIT */, NULL);
        if (!IsBusy(hr))
            break;
    }
    *pitch = GAME_VAR(uint32_t, kDescNonNt4 + kDescPitch);
    *bits = (void *)GAME_VAR(uintptr_t, kDescNonNt4 + kDescSurface);
    return hr;
}

uint32_t GfxSurfaceNonNt4::Unlock(GfxSurfaceNonNt4 *self)
{
    void *s = self->surface4;
    return ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x80))(s, NULL);
}

uint32_t GfxSurfaceNonNt4::IsLost(GfxSurfaceNonNt4 *self)
{
    void *s = self->surface4;
    return ((uint32_t(CC_STDCALL *)(void *))Slot(s, 0x60))(s);
}

uint32_t GfxSurfaceNonNt4::Restore(GfxSurfaceNonNt4 *self)
{
    void *s = self->surface4;
    return ((uint32_t(CC_STDCALL *)(void *))Slot(s, 0x6C))(s);
}

uint32_t GfxSurfaceNonNt4::Destroy(GfxSurfaceNonNt4 *self)
{
    void *s = self->surface4;
    if (s == NULL)
        return 0;
    return ((uint32_t(CC_STDCALL *)(void *))Slot(s, 0x08))(s); /* IUnknown::Release */
}

uint32_t GfxSurfaceNonNt4::CreateSurface(GfxSurfaceNonNt4 *self, void *ddObj, uint32_t width, uint32_t height,
                                         uint8_t useVideoMemory, uint8_t wants3DDevice, uint8_t isTexture,
                                         uint32_t pixelFormatKind, uint8_t isPrimary, uint8_t wantsFlipChain,
                                         uint8_t wantsBackBuffer)
{
    GAME_VAR(uint32_t, kDescNt4 + kDescFlags) = kDdsdCaps;
    if (isPrimary) {
        GAME_VAR(uint32_t, kDescNt4 + kDescCaps) = kDdscapsPrimary;
        if (wantsBackBuffer) {
            GAME_VAR(uint32_t, kDescNt4 + kDescCaps) = 0x4218; /* VIDEOMEMORY | PRIMARYSURFACE | FLIP | COMPLEX */
            GAME_VAR(uint32_t, kDescNt4 + kDescFlags) = 0x21;  /* CAPS | BACKBUFFERCOUNT */
            GAME_VAR(uint32_t, kDescNt4 + kDescBackBuffers) = 1;
        }
    } else {
        GAME_VAR(uint32_t, kDescNt4 + kDescWidth) = width;
        GAME_VAR(uint32_t, kDescNt4 + kDescFlags) = 0x1007; /* CAPS | HEIGHT | WIDTH | PIXELFORMAT */
        GAME_VAR(uint32_t, kDescNt4 + kDescHeight) = height;
        GAME_VAR(uint32_t, kDescNt4 + kDescPfFlags) = kDdpfRgb;
        GAME_VAR(uint32_t, kDescNt4 + kDescPfFourCC) = 0;
        GAME_VAR(uint32_t, kDescNt4 + kDescPfBitCount) = 0x10;
        if (pixelFormatKind == 1) {
            GAME_VAR(uint32_t, kDescNt4 + kDescPfRMask) = 0x7C00; /* 555 */
            GAME_VAR(uint32_t, kDescNt4 + kDescPfGMask) = 0x3E0;
        } else {
            GAME_VAR(uint32_t, kDescNt4 + kDescPfRMask) = 0xF800; /* 565 */
            GAME_VAR(uint32_t, kDescNt4 + kDescPfGMask) = 0x7E0;
        }
        GAME_VAR(uint32_t, kDescNt4 + kDescPfBMask) = 0x1F;
        GAME_VAR(uint32_t, kDescNt4 + kDescPfAMask) = 0;
        uint32_t caps;
        if (isTexture) {
            if (pixelFormatKind == 2) {
                GAME_VAR(uint32_t, kDescNt4 + kDescPfRMask) = 0xF00; /* 4444 */
                GAME_VAR(uint32_t, kDescNt4 + kDescPfGMask) = 0xF0;
                GAME_VAR(uint32_t, kDescNt4 + kDescPfBMask) = 0xF;
                GAME_VAR(uint32_t, kDescNt4 + kDescPfAMask) = 0xF000;
                GAME_VAR(uint32_t, kDescNt4 + kDescPfFlags) = kDdpfRgb | kDdpfAlphaPixels;
            }
            caps = kDdscapsTexture;
        } else {
            caps = kDdscapsOffscreenPlain;
        }
        caps |= useVideoMemory ? kDdscapsVideoMemory : kDdscapsSystemMemory;
        if (wants3DDevice && !isTexture)
            caps |= kDdscaps3DDevice;
        if (wantsFlipChain && wantsBackBuffer) {
            caps |= 0x4018; /* VIDEOMEMORY | FLIP | COMPLEX | BACKBUFFER */
            GAME_VAR(uint32_t, kDescNt4 + kDescFlags) = 0x1027;
            GAME_VAR(uint32_t, kDescNt4 + kDescBackBuffers) = 1;
        }
        GAME_VAR(uint32_t, kDescNt4 + kDescCaps) = caps;
    }
    /* IDirectDraw::CreateSurface(desc, &wrapped8, NULL) through slot 0x18 of the DirectDraw object */
    return ((uint32_t(CC_STDCALL *)(void *, void *, void *, void *))Slot(ddObj, 0x18))(
        ddObj, (void *)kDescNt4, &self->wrapped8, NULL);
}

void *GfxSurfaceNonNt4::GetWrapped(GfxSurfaceNonNt4 *self)
{
    return self->wrapped8;
}

void *GfxSurfaceNonNt4::SetWrapped(GfxSurfaceNonNt4 *self, void *surface)
{
    self->flag = 1;
    self->wrapped8 = surface;
    return surface;
}

/* hook entries: thiscall, forwarding to the members */

GfxSurfaceNonNt4 *CC_THISCALL S4R_GfxSurfaceNonNt4_Construct(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::Construct(self);
}

GfxSurfaceNonNt4 *CC_THISCALL S4R_GfxSurfaceNonNt4_ConstructNt4(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::ConstructNt4(self);
}

uint8_t CC_THISCALL S4R_GfxSurfaceNonNt4_GetFlag(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::GetFlag(self);
}

uint8_t CC_THISCALL S4R_GfxSurfaceNonNt4_GetFlagSecond(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::GetFlagSecond(self);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_FlipWait(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::FlipWait(self);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_FlipWaitWrapped(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::FlipWaitWrapped(self);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_Blit(GfxSurfaceNonNt4 *self, void *dest, GfxSurfaceNonNt4 *source,
                                               void *srcRect, uint32_t flags, void *fx)
{
    return GfxSurfaceNonNt4::Blit(self, dest, source, srcRect, flags, fx);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_BlitWrapped(GfxSurfaceNonNt4 *self, void *dest, GfxSurfaceNonNt4 *source,
                                                      void *srcRect, uint32_t flags, void *fx)
{
    return GfxSurfaceNonNt4::BlitWrapped(self, dest, source, srcRect, flags, fx);
}

void *CC_THISCALL S4R_GfxSurfaceNonNt4_GetSurface4(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::GetSurface4(self);
}

void *CC_THISCALL S4R_GfxSurfaceNonNt4_SetSurface4(GfxSurfaceNonNt4 *self, void *surface)
{
    return GfxSurfaceNonNt4::SetSurface4(self, surface);
}

void *CC_THISCALL S4R_GfxSurfaceNonNt4_GetBackBuffer(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::GetBackBuffer(self);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_SetClipper(GfxSurfaceNonNt4 *self, void *clipper)
{
    return GfxSurfaceNonNt4::SetClipper(self, clipper);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_SetColorKey(GfxSurfaceNonNt4 *self, uint32_t flags, void *key)
{
    return GfxSurfaceNonNt4::SetColorKey(self, flags, key);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_GetPixelFormat(GfxSurfaceNonNt4 *self, uint8_t *is555)
{
    return GfxSurfaceNonNt4::GetPixelFormat(self, is555);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_GetBitDepth(GfxSurfaceNonNt4 *self, uint32_t *bits)
{
    return GfxSurfaceNonNt4::GetBitDepth(self, bits);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_GetSize(GfxSurfaceNonNt4 *self, uint32_t *width, uint32_t *height)
{
    return GfxSurfaceNonNt4::GetSize(self, width, height);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_ColorFill(GfxSurfaceNonNt4 *self, void *fx)
{
    return GfxSurfaceNonNt4::ColorFill(self, fx);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_FillRect(GfxSurfaceNonNt4 *self, int32_t left, int32_t top, int32_t right,
                                                   int32_t bottom, void *fx)
{
    return GfxSurfaceNonNt4::FillRect(self, left, top, right, bottom, fx);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_GetDC(GfxSurfaceNonNt4 *self, void *hdc)
{
    return GfxSurfaceNonNt4::GetDC(self, hdc);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_ReleaseDC(GfxSurfaceNonNt4 *self, void *hdc)
{
    return GfxSurfaceNonNt4::ReleaseDC(self, hdc);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_Lock(GfxSurfaceNonNt4 *self, uint32_t *pitch, void **bits, uint32_t unused)
{
    return GfxSurfaceNonNt4::Lock(self, pitch, bits, unused);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_Unlock(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::Unlock(self);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_IsLost(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::IsLost(self);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_Restore(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::Restore(self);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_Destroy(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::Destroy(self);
}

uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_CreateSurface(GfxSurfaceNonNt4 *self, void *ddObj, uint32_t width,
                                                        uint32_t height, uint8_t useVideoMemory, uint8_t wants3DDevice,
                                                        uint8_t isTexture, uint32_t pixelFormatKind,
                                                        uint8_t isPrimary, uint8_t wantsFlipChain,
                                                        uint8_t wantsBackBuffer)
{
    return GfxSurfaceNonNt4::CreateSurface(self, ddObj, width, height, useVideoMemory, wants3DDevice, isTexture,
                                           pixelFormatKind, isPrimary, wantsFlipChain, wantsBackBuffer);
}

void *CC_THISCALL S4R_GfxSurfaceNonNt4_GetWrapped(GfxSurfaceNonNt4 *self)
{
    return GfxSurfaceNonNt4::GetWrapped(self);
}

void *CC_THISCALL S4R_GfxSurfaceNonNt4_SetWrapped(GfxSurfaceNonNt4 *self, void *surface)
{
    return GfxSurfaceNonNt4::SetWrapped(self, surface);
}

} // namespace engine::gfxengine

/*
 * GfxSurfaceNt4.cpp - the surface wrapper methods of vtable 0x18C33214 (see GfxSurfaceNt4.hpp). Most forward to the
 * inner IDirectDrawSurface7 at +0x08 (COM: stdcall, the object as the first argument). The static DDSURFACEDESC2 at
 * 0x18C40824 is the one GetSurfaceDesc, Lock and Create fill.
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/GfxSurfaceNt4.hpp"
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
constexpr uint32_t kDdsdCaps = 0x1;
constexpr uint32_t kDdpfRgb = 0x40;
constexpr uint32_t kDdpfAlphaPixels = 0x1;
constexpr uint32_t kDdscapsPrimary = 0x200;
constexpr uint32_t kDdscapsOffscreenPlain = 0x40;
constexpr uint32_t kDdscapsTexture = 0x1000;
constexpr uint32_t kDdscaps3DDevice = 0x2000;
constexpr uint32_t kDdscapsSystemMemory = 0x800;
constexpr uint32_t kDdscapsVideoMemory = 0x4000;
const uintptr_t kStaticSurfaceDesc = (GFX_ADDR(S4R_surfaceDescs) + 0x7C);    /* the DDSURFACEDESC2 of GetSurfaceDesc and Lock */
const uintptr_t kStaticFillDdBltFx = GFX_ADDR(S4R_staticFill);    /* the DDBLTFX used when a fill has none */

/* the width and the height of the static DDSURFACEDESC2 (dwWidth at +0x0C, dwHeight at +0x08) */

/* the COM slot of the object at the byte offset of its vtable */
void *Slot(const void *object, uint32_t offset)
{
    void *const *vtable = *static_cast<void *const *const *>(object);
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

uint32_t GfxSurfaceNt4::SetClipper(void *clipper)
{
    return ((uint32_t(CC_STDCALL *)(void *, void *))Slot(wrapped8, 0x70))(wrapped8, clipper);
}

uint32_t GfxSurfaceNt4::SetColorKey(uint32_t flags, void *colourKey)
{
    return ((uint32_t(CC_STDCALL *)(void *, uint32_t, void *))Slot(wrapped8, 0x74))(wrapped8, flags, colourKey);
}

uint32_t GfxSurfaceNt4::GetPixelFormat(uint8_t *is555)
{
    uint32_t format[8] = {0}; /* DDPIXELFORMAT: dwSize, dwFlags, dwFourCC, dwRGBBitCount, masks */
    format[0] = kDdPixelFormatSize;
    const uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))Slot(wrapped8, 0x54))(wrapped8, format);

    const uint8_t flag = (format[0x14 / 4] == kGreen555Mask) ? 1 : 0;
    *is555 = flag;
    DdBltFx::StaticFill().SetFillColor(0, 0, 0, flag);
    PackFillColour(reinterpret_cast<uintptr_t>(&DdBltFx::FillA()), 0, 0, 0, 0);
    PackFillColour(reinterpret_cast<uintptr_t>(&DdBltFx::FillB()), 0, 0xFF, 0, 0xFF);
    return hr;
}

void *GfxSurfaceNt4::BackBuffer()
{
    const uint32_t kDdsCapsBackBuffer = 0x4; /* DDSCAPS_BACKBUFFER */
    void *backBuffer = NULL;
    uint32_t caps = kDdsCapsBackBuffer;
    const uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *))Slot(wrapped8, 0x30))(wrapped8, &caps,
                                                                                           &backBuffer);
    return hr == 0 ? backBuffer : NULL;
}

uint32_t GfxSurfaceNt4::GetBitDepth(uint32_t *out)
{
    uint32_t format[8] = {0};
    format[0] = kDdPixelFormatSize;
    const uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))Slot(wrapped8, 0x54))(wrapped8, format);
    *out = format[0x0C / 4]; /* dwRGBBitCount */
    return hr;
}

uint32_t GfxSurfaceNt4::GetSize(uint32_t *width, uint32_t *height)
{
    const uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))Slot(wrapped8, 0x58))(
        wrapped8, reinterpret_cast<void *>(kStaticSurfaceDesc));
    *width = GfxSurfaceDescPair::StaticSurfaceDesc().width;
    *height = GfxSurfaceDescPair::StaticSurfaceDesc().height;
    return hr;
}

uint32_t GfxSurfaceNt4::ColorFill(void *fx)
{
    void *const drawFx = (fx != NULL) ? fx : reinterpret_cast<void *>(kStaticFillDdBltFx);
    uint32_t hr;
    do {
        hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, void *, uint32_t, void *))Slot(wrapped8, 0x14))(
            wrapped8, NULL, NULL, NULL, kBltFillFlags, drawFx);
    } while (IsBusy(hr));
    return hr;
}

uint32_t GfxSurfaceNt4::FillRect(int32_t left, int32_t top, int32_t right, int32_t bottom, void *fx)
{
    RECT rect;
    rect.left = left;
    rect.top = top;
    rect.right = right;
    rect.bottom = bottom;
    void *const drawFx = (fx != NULL) ? fx : reinterpret_cast<void *>(kStaticFillDdBltFx);
    uint32_t hr;
    do {
        hr = ((uint32_t(CC_STDCALL *)(void *, RECT *, void *, void *, uint32_t, void *))Slot(wrapped8, 0x14))(
            wrapped8, &rect, NULL, NULL, kBltFillFlags, drawFx);
    } while (IsBusy(hr));
    return hr;
}

uint32_t GfxSurfaceNt4::GetDC(HDC *dc)
{
    uint32_t hr;
    do {
        hr = ((uint32_t(CC_STDCALL *)(void *, HDC *))Slot(wrapped8, 0x44))(wrapped8, dc);
    } while (IsBusy(hr));
    return hr;
}

uint32_t GfxSurfaceNt4::ReleaseDC(HDC dc)
{
    return ((uint32_t(CC_STDCALL *)(void *, HDC))Slot(wrapped8, 0x68))(wrapped8, dc);
}

uint32_t GfxSurfaceNt4::Lock(uint32_t *pitch, void **bits, uint32_t unused)
{
    (void)unused; /* the original does not read its third argument */
    uint32_t hr;
    do {
        hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, uint32_t, void *))Slot(wrapped8, 0x64))(
            wrapped8, NULL, reinterpret_cast<void *>(kStaticSurfaceDesc), kLockFlags, NULL);
    } while (IsBusy(hr));
    *pitch = GfxSurfaceDescPair::StaticSurfaceDesc().pitch;
    *bits = reinterpret_cast<void *>(static_cast<uintptr_t>(GfxSurfaceDescPair::StaticSurfaceDesc().surface));
    return hr;
}

uint32_t GfxSurfaceNt4::Unlock()
{
    return ((uint32_t(CC_STDCALL *)(void *, void *))Slot(wrapped8, 0x80))(wrapped8, NULL);
}

uint32_t GfxSurfaceNt4::IsLost()
{
    return ((uint32_t(CC_STDCALL *)(void *))Slot(wrapped8, 0x60))(wrapped8);
}

uint32_t GfxSurfaceNt4::Restore()
{
    return ((uint32_t(CC_STDCALL *)(void *))Slot(wrapped8, 0x6C))(wrapped8);
}

uint32_t GfxSurfaceNt4::Destroy()
{
    if (wrapped8 == NULL)
        return 0;
    return ((uint32_t(CC_STDCALL *)(void *))Slot(wrapped8, 0x08))(wrapped8);
}

GfxSurfaceNt4::GfxSurfaceNt4()
{
    wrapped8 = NULL;
    flag = 0;
}

uint32_t GfxSurfaceNt4::Flip()
{
    return ((uint32_t(CC_STDCALL *)(void *, void *, uint32_t))Slot(wrapped8, 0x2C))(wrapped8, NULL, 1);
}

uint32_t GfxSurfaceNt4::Blit(const void *destination, GfxSurface *source, const void *sourceRectangle, uint32_t flags,
                             void *fx)
{
    for (;;) {
        void *s = wrapped8;
        uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, void *, uint32_t, void *))Slot(s, 0x14))(
            s, const_cast<void *>(destination), source->wrapped8, const_cast<void *>(sourceRectangle), flags, fx);
        if (!IsBusy(hr))
            return hr;
    }
}

uint32_t GfxSurfaceNt4::Create(void *directDraw, uint32_t width, uint32_t height, uint8_t useVideoMemory,
                               uint8_t wants3DDevice, uint8_t isTexture, uint32_t pixelFormatKind, uint8_t isPrimary,
                               uint8_t wantsFlipChain, uint8_t wantsBackBuffer)
{
    GfxSurfaceDescPair::Desc7 &desc = GfxSurfaceDescPair::StaticSurfaceDesc();
    desc.flags = kDdsdCaps;
    if (isPrimary) {
        desc.caps = kDdscapsPrimary;
        if (wantsBackBuffer) {
            desc.caps = 0x4218; /* VIDEOMEMORY | PRIMARYSURFACE | FLIP | COMPLEX */
            desc.flags = 0x21;  /* CAPS | BACKBUFFERCOUNT */
            desc.backBufferCount = 1;
        }
    } else {
        desc.width = width;
        desc.flags = 0x1007; /* CAPS | HEIGHT | WIDTH | PIXELFORMAT */
        desc.height = height;
        desc.formatFlags = kDdpfRgb;
        desc.fourCC = 0;
        desc.bitCount = 0x10;
        if (pixelFormatKind == 1) {
            desc.redMask = 0x7C00; /* 555 */
            desc.greenMask = 0x3E0;
        } else {
            desc.redMask = 0xF800; /* 565 */
            desc.greenMask = 0x7E0;
        }
        desc.blueMask = 0x1F;
        desc.alphaMask = 0;
        uint32_t surfaceCaps;
        if (isTexture) {
            if (pixelFormatKind == 2) {
                desc.redMask = 0xF00; /* 4444 */
                desc.greenMask = 0xF0;
                desc.blueMask = 0xF;
                desc.alphaMask = 0xF000;
                desc.formatFlags = kDdpfRgb | kDdpfAlphaPixels;
            }
            surfaceCaps = kDdscapsTexture;
        } else {
            surfaceCaps = kDdscapsOffscreenPlain;
        }
        surfaceCaps |= useVideoMemory ? kDdscapsVideoMemory : kDdscapsSystemMemory;
        if (wants3DDevice && !isTexture)
            surfaceCaps |= kDdscaps3DDevice;
        if (wantsFlipChain && wantsBackBuffer) {
            surfaceCaps |= 0x4018; /* VIDEOMEMORY | FLIP | COMPLEX | BACKBUFFER */
            desc.flags = 0x1027;
            desc.backBufferCount = 1;
        }
        desc.caps = surfaceCaps;
    }
    /* IDirectDraw::CreateSurface(desc, &wrapped8, NULL) through slot 0x18 of the DirectDraw object */
    return ((uint32_t(CC_STDCALL *)(void *, void *, void *, void *))Slot(directDraw, 0x18))(
        directDraw, &desc, &wrapped8, NULL);
}

void *GfxSurfaceNt4::Inner()
{
    return wrapped8;
}

void *GfxSurfaceNt4::SetInner(void *surface)
{
    flag = 1;
    wrapped8 = surface;
    return surface;
}

} // namespace engine::gfxengine

/*
 * GfxSurfaceNonNt4.cpp - the surface wrapper methods of vtable 0x18C331C0 (see GfxSurfaceNonNt4.hpp; Create is in
 * GfxSurfaceCreate.cpp). Every body follows
 * the original's disassembly; the COM calls are stdcall (the object is the first stack argument) and go through the
 * inner object's vtable by byte offset. The return values are the ones the original leaves in eax.
 *
 * Notes on the original, kept as they are:
 * - the busy codes 0x8876021C and 0x887601AE are repeated by the Blt, GetDC and fill loops (the names are those of
 *   GfxSurfaceNt4.cpp, not verified here);
 * - GetPixelFormat passes (eax & ~0xFF) | is555 to the packer 0x18C03350 (sete only writes al);
 * - the descriptor of GetSize and Lock is the static DDSURFACEDESC of the non-NT4 path at 0x18C407A8.
 */
#include "engine/EditorEngineSupport.hpp"
#include "engine/gfxengine/GfxSurfaceNonNt4.hpp"
#include "engine/gfxengine/DdBltFx.hpp"
#include "engine/gfxengine/GfxSurfaceDescPair.hpp"

namespace engine::gfxengine {

namespace {

constexpr uint32_t kDdErrWasStillDrawing = 0x8876021Cu;
constexpr uint32_t kDdErrSurfaceBusy = 0x887601AEu;
constexpr uint32_t kBltAsyncColorFill = 0x600;

/* the DDSURFACEDESC2 of GetSize and Lock (0x18C407A8) is GfxSurfaceDescPair::StaticDesc7() */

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

GfxSurfaceNonNt4::GfxSurfaceNonNt4()
{
    wrapped8 = NULL;
    surface4 = NULL;
    flag = 0;
}

uint32_t GfxSurfaceNonNt4::Flip()
{
    void *s = surface4;
    return ((uint32_t(CC_STDCALL *)(void *, void *, uint32_t))Slot(s, 0x2C))(s, NULL, 1);
}

uint32_t GfxSurfaceNonNt4::Blit(const void *destination, GfxSurface *source, const void *sourceRectangle, uint32_t flags,
                                void *fx)
{
    for (;;) {
        void *s = surface4;
        uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, void *, uint32_t, void *))Slot(s, 0x14))(
            s, const_cast<void *>(destination), source->surface4, const_cast<void *>(sourceRectangle), flags, fx);
        if (!IsBusy(hr))
            return hr;
    }
}

void *GfxSurfaceNonNt4::Inner()
{
    return surface4;
}

void *GfxSurfaceNonNt4::SetInner(void *surface)
{
    flag = 1;
    surface4 = surface;
    return surface;
}

void *GfxSurfaceNonNt4::BackBuffer()
{
    DdsCaps2 caps = {kDdscapsBackBuffer, 0, 0, 0};
    void *backBuffer = NULL;
    void *s = surface4;
    uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, DdsCaps2 *, void **))Slot(s, 0x30))(s, &caps, &backBuffer);
    return hr == 0 ? backBuffer : NULL;
}

uint32_t GfxSurfaceNonNt4::SetClipper(void *clipper)
{
    void *s = surface4;
    return ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x70))(s, clipper);
}

uint32_t GfxSurfaceNonNt4::SetColorKey(uint32_t flags, void *key)
{
    void *s = surface4;
    return ((uint32_t(CC_STDCALL *)(void *, uint32_t, void *))Slot(s, 0x74))(s, flags, key);
}

uint32_t GfxSurfaceNonNt4::GetPixelFormat(uint8_t *is555)
{
    uint32_t pf[8] = {0};
    pf[0] = 0x20; /* dwSize of a DDPIXELFORMAT */
    void *s = surface4;
    uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x54))(s, pf);
    /* the green mask (pf +0x14) of a 555 format is 0x3E0 */
    uint32_t packedIs555 = (hr & 0xFFFFFF00u) | (pf[5] == 0x3E0 ? 1u : 0u);
    *is555 = (uint8_t)packedIs555;
    DdBltFx::StaticFill().SetFillColor(0, 0, 0, static_cast<uint8_t>(packedIs555));
    DdBltFx::FillA().SetFillColor4444(0, 0, 0, 0);
    DdBltFx::FillB().SetFillColor4444(0, 0xFF, 0, 0xFF);
    return hr;
}

uint32_t GfxSurfaceNonNt4::GetBitDepth(uint32_t *bits)
{
    uint32_t pf[8] = {0};
    pf[0] = 0x20;
    void *s = surface4;
    uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x54))(s, pf);
    *bits = pf[3]; /* dwRGBBitCount */
    return hr;
}

uint32_t GfxSurfaceNonNt4::GetSize(uint32_t *width, uint32_t *height)
{
    void *s = surface4;
    uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x58))(s, &GfxSurfaceDescPair::StaticDesc7());
    *width = GfxSurfaceDescPair::StaticDesc7().width;
    *height = GfxSurfaceDescPair::StaticDesc7().height;
    return hr;
}

uint32_t GfxSurfaceNonNt4::ColorFill(void *fx)
{
    void *bltFx = fx != NULL ? fx : static_cast<void *>(&DdBltFx::StaticFill());
    for (;;) {
        void *s = surface4;
        uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, void *, uint32_t, void *))Slot(s, 0x14))(
            s, NULL, NULL, NULL, kBltAsyncColorFill, bltFx);
        if (!IsBusy(hr))
            return hr;
    }
}

uint32_t GfxSurfaceNonNt4::FillRect(int32_t left, int32_t top, int32_t right, int32_t bottom, void *fx)
{
    RECT rect = {left, top, right, bottom};
    void *bltFx = fx != NULL ? fx : static_cast<void *>(&DdBltFx::StaticFill());
    for (;;) {
        void *s = surface4;
        uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, void *, uint32_t, void *))Slot(s, 0x14))(
            s, &rect, NULL, NULL, kBltAsyncColorFill, bltFx);
        if (!IsBusy(hr))
            return hr;
    }
}

uint32_t GfxSurfaceNonNt4::GetDC(HDC *hdc)
{
    for (;;) {
        void *s = surface4;
        uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x44))(s, hdc);
        if (!IsBusy(hr))
            return hr;
    }
}

uint32_t GfxSurfaceNonNt4::ReleaseDC(HDC hdc)
{
    void *s = surface4;
    return ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x68))(s, hdc);
}

uint32_t GfxSurfaceNonNt4::Lock(uint32_t *pitch, void **bits, uint32_t unused)
{
    (void)unused; /* the original does not read its third argument */
    uint32_t hr;
    for (;;) {
        void *s = surface4;
        hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *, uint32_t, void *))Slot(s, 0x64))(
            s, NULL, &GfxSurfaceDescPair::StaticDesc7(), 1 /* DDLOCK_WAIT */, NULL);
        if (!IsBusy(hr))
            break;
    }
    *pitch = GfxSurfaceDescPair::StaticDesc7().pitch;
    *bits = reinterpret_cast<void *>(static_cast<uintptr_t>(GfxSurfaceDescPair::StaticDesc7().surface));
    return hr;
}

uint32_t GfxSurfaceNonNt4::Unlock()
{
    void *s = surface4;
    return ((uint32_t(CC_STDCALL *)(void *, void *))Slot(s, 0x80))(s, NULL);
}

uint32_t GfxSurfaceNonNt4::IsLost()
{
    void *s = surface4;
    return ((uint32_t(CC_STDCALL *)(void *))Slot(s, 0x60))(s);
}

uint32_t GfxSurfaceNonNt4::Restore()
{
    void *s = surface4;
    return ((uint32_t(CC_STDCALL *)(void *))Slot(s, 0x6C))(s);
}

uint32_t GfxSurfaceNonNt4::Destroy()
{
    void *s = surface4;
    if (s == NULL)
        return 0;
    return ((uint32_t(CC_STDCALL *)(void *))Slot(s, 0x08))(s); /* IUnknown::Release */
}

} // namespace engine::gfxengine

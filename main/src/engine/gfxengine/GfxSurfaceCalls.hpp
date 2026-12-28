/*
 * GfxSurfaceCalls.hpp - GfxSurfaceCalls: the virtual calls of the surface wrapper (GfxSurface) by byte offset, all
 * thiscall. It has the argument lists that the rebuilt callers push; GfxSurface::VTable names fewer slots.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXSURFACECALLS_HPP
#define S4R_ENGINE_GFXENGINE_GFXSURFACECALLS_HPP

#include "msvc6.h"
#include "engine/gfxengine/GfxSurface.hpp"

namespace engine::gfxengine {

struct GfxSurfaceCalls {
    static constexpr uint32_t kBlitKeySource = 0x8000;              /* DDBLT_KEYSRC */
    static constexpr uint32_t kSurfaceLost = 0x887601C2;            /* DDERR_SURFACELOST */

    static void *Slot(GfxSurface *s, uint32_t offset) { return (*(void ***)s)[offset / 4]; }

    static void Destroy(GfxSurface *s)                                          /* 0x00 */
    { ((void(CC_THISCALL *)(void *))Slot(s, 0x00))(s); }
    static uint32_t Restore(GfxSurface *s)                                      /* 0x04 */
    { return ((uint32_t(CC_THISCALL *)(void *))Slot(s, 0x04))(s); }
    static uint32_t IsLost(GfxSurface *s)                                       /* 0x08 */
    { return ((uint32_t(CC_THISCALL *)(void *))Slot(s, 0x08))(s); }
    static uint32_t Clear(GfxSurface *s)                                        /* 0x10, no stack argument */
    { return ((uint32_t(CC_THISCALL *)(void *))Slot(s, 0x10))(s); }
    static uint32_t Clear(GfxSurface *s, uint32_t value)                        /* 0x10 */
    { return ((uint32_t(CC_THISCALL *)(void *, uint32_t))Slot(s, 0x10))(s, value); }
    static uint32_t Blit(GfxSurface *s, const RECT *dest, GfxSurface *source, const RECT *sourceRect, uint32_t flags,
                         void *fx = NULL)                                       /* 0x14 */
    {
        return ((uint32_t(CC_THISCALL *)(void *, const RECT *, void *, const RECT *, uint32_t, void *))Slot(s, 0x14))(
            s, dest, source, sourceRect, flags, fx);
    }
    static uint32_t Flip(GfxSurface *s)                                         /* 0x18 */
    { return ((uint32_t(CC_THISCALL *)(void *))Slot(s, 0x18))(s); }
    static uint32_t Lock(GfxSurface *s, uint32_t *pitch, uint16_t **bits, uint32_t mode) /* 0x1C */
    { return ((uint32_t(CC_THISCALL *)(void *, uint32_t *, uint16_t **, uint32_t))Slot(s, 0x1C))(s, pitch, bits, mode); }
    static uint32_t Unlock(GfxSurface *s)                                       /* 0x20 */
    { return ((uint32_t(CC_THISCALL *)(void *))Slot(s, 0x20))(s); }
    static uint32_t GetDC(GfxSurface *s, HDC *dc)                               /* 0x24 */
    { return ((uint32_t(CC_THISCALL *)(void *, HDC *))Slot(s, 0x24))(s, dc); }
    static uint32_t ReleaseDC(GfxSurface *s, HDC dc)                            /* 0x28 */
    { return ((uint32_t(CC_THISCALL *)(void *, HDC))Slot(s, 0x28))(s, dc); }
    static uint32_t Create(GfxSurface *s, void *target, uint32_t w, uint32_t h, uint32_t useVideoMemory, uint32_t wants3DDevice, uint32_t isTexture,
                           uint32_t pixelFormatKind, uint32_t isPrimary, uint32_t wantsFlipChain, uint32_t wantsBackBuffer) /* 0x2C */
    {
        return ((uint32_t(CC_THISCALL *)(void *, void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                                         uint32_t, uint32_t, uint32_t))Slot(s, 0x2C))(s, target, w, h, useVideoMemory, wants3DDevice, isTexture, pixelFormatKind,
                                                                                      isPrimary, wantsFlipChain, wantsBackBuffer);
    }
    static uint32_t SetColorKey(GfxSurface *s, uint32_t which, void *key)       /* 0x30 */
    { return ((uint32_t(CC_THISCALL *)(void *, uint32_t, void *))Slot(s, 0x30))(s, which, key); }
    static uint32_t GetPixelFormat(GfxSurface *s, uint32_t *out)                /* 0x34 */
    { return ((uint32_t(CC_THISCALL *)(void *, uint32_t *))Slot(s, 0x34))(s, out); }
    static uint32_t GetBitDepth(GfxSurface *s, uint32_t *out)                   /* 0x38 */
    { return ((uint32_t(CC_THISCALL *)(void *, uint32_t *))Slot(s, 0x38))(s, out); }
    static uint32_t GetSize(GfxSurface *s, int32_t *width, int32_t *height)     /* 0x3C */
    { return ((uint32_t(CC_THISCALL *)(void *, int32_t *, int32_t *))Slot(s, 0x3C))(s, width, height); }
    static uint32_t SetClipper(GfxSurface *s, void *clipper)                    /* 0x40 */
    { return ((uint32_t(CC_THISCALL *)(void *, void *))Slot(s, 0x40))(s, clipper); }
    static void *Inner(GfxSurface *s)                                           /* 0x44: the wrapped surface */
    { return ((void *(CC_THISCALL *)(void *))Slot(s, 0x44))(s); }
    static uint32_t SetInner(GfxSurface *s, uint32_t surface)                   /* 0x48 */
    { return ((uint32_t(CC_THISCALL *)(void *, uint32_t))Slot(s, 0x48))(s, surface); }
    static uint32_t BackBuffer(GfxSurface *s)                                   /* 0x4C */
    { return ((uint32_t(CC_THISCALL *)(void *))Slot(s, 0x4C))(s); }
    static bool Slot50(GfxSurface *s)                                           /* 0x50: unknown; returns al */
    { return ((bool(CC_THISCALL *)(void *))Slot(s, 0x50))(s); }
};

} // namespace engine::gfxengine

#endif

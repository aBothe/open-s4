/*
 * GfxSurface.hpp - the surface wrapper of GfxEngine.dll (made by NewSurface, 0x18C04390; the vtable at 0x18C33214 for the
 * landscape surface). A wrapper is not a DirectX interface: it holds the vtable pointer and the IDirectDrawSurface7 it
 * wraps (the IsLost wrapper of the landscape surface calls the inner object at +0x08, slot 24).
 *
 * The slot names are GUESSES from the call sites in GfxDevice.cpp, GfxDevice_InitCommon.cpp and RebuiltGfxEngine.cpp
 * (the wrapper's own code is not rebuilt). Each slot is pinned by a static_assert to its byte offset.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXSURFACE_HPP
#define S4R_ENGINE_GFXENGINE_GFXSURFACE_HPP

#include "msvc6.h"
#include <stddef.h>

namespace engine::directx {
struct IDirectDrawSurface7;
}

namespace engine::gfxengine {

struct GfxSurface {
    /* the wrapper's vtable; every slot is called with the wrapper as the first argument, thiscall */
    struct VTable {
        void (CC_THISCALL *Destroy)(GfxSurface *self);                     /* 0x00: called before GfxDelete (guess) */
        void *slot1To3[3];
        uint32_t (CC_THISCALL *Slot10)(GfxSurface *self, uint32_t a);       /* 0x10: called with 0 (minimap) or read (guess) */
        void *slot5To10[6];         /* slots 5..10 (not called by the rebuild) */
        uint32_t (CC_THISCALL *Create)(GfxSurface *self, void *target, uint32_t w, uint32_t h, uint32_t useVideoMemory, uint32_t wants3DDevice,
                                       uint32_t isTexture, uint32_t pixelFormatKind, uint32_t isPrimary, uint32_t wantsFlipChain, uint32_t wantsBackBuffer); /* 0x2C (guess: create the surface on target) */
        uint32_t (CC_THISCALL *SetColorKey)(GfxSurface *self, uint32_t which, void *key);   /* 0x30 (guess: colour key, 8) */
        uint32_t (CC_THISCALL *GetPixelFormat)(GfxSurface *self, uint32_t *out);            /* 0x34 (guess) */
        uint32_t (CC_THISCALL *GetBitDepth)(GfxSurface *self, uint32_t *out);               /* 0x38 (guess) */
        uint32_t (CC_THISCALL *GetSize)(GfxSurface *self, uint32_t *w, uint32_t *h);        /* 0x3C (guess) */
        uint32_t (CC_THISCALL *SetClipper)(GfxSurface *self, uint32_t clipper);             /* 0x40 (guess: the primary's clipper) */
    };
    static_assert(offsetof(VTable, Destroy) == 0x00, "GfxSurface slot 0x00");
    static_assert(offsetof(VTable, Slot10) == 0x10, "GfxSurface slot 0x10");
    static_assert(offsetof(VTable, Create) == 0x2C, "GfxSurface slot 0x2C");
    static_assert(offsetof(VTable, SetColorKey) == 0x30, "GfxSurface slot 0x30");
    static_assert(offsetof(VTable, GetPixelFormat) == 0x34, "GfxSurface slot 0x34");
    static_assert(offsetof(VTable, GetBitDepth) == 0x38, "GfxSurface slot 0x38");
    static_assert(offsetof(VTable, GetSize) == 0x3C, "GfxSurface slot 0x3C");
    static_assert(offsetof(VTable, SetClipper) == 0x40, "GfxSurface slot 0x40");

    const VTable *vtable;                       /* +0x00 */
    uint32_t reserved04;                         /* +0x04 (not named by the rebuild) */
    engine::directx::IDirectDrawSurface7 *inner; /* +0x08 the wrapped IDirectDrawSurface7 */

    /* The methods below are the wrapper's own code (thiscall). Each one forwards to the inner IDirectDrawSurface7 through
     * its vtable slot (the byte offset is in the comment). The loops repeat a call while it returns
     * DDERR_WASSTILLDRAWING or DDERR_SURFACEBUSY. */
    uint32_t InnerSetClipper(void *clipper);                                    /* 0x18C04C00, ret 4: slot 0x70 */
    uint32_t InnerSetColorKey(uint32_t flags, void *colourKey);                  /* 0x18C04C20, ret 8: slot 0x74 */
    /* 0x18C04C40, ret 4: the pixel format of the inner surface (slot 0x54); *is555 is set when its green mask is 0x3E0,
     * and the three static solid fills (DdBltFx at 0x18C40890, the objects at 0x18C3B730 and 0x18C3B6C8) are packed */
    uint32_t InitSolidFills(uint8_t *is555);
    /* 0x18C04BD0, ret 0 (thiscall): GetAttachedSurface(DDSCAPS_BACKBUFFER) of the inner surface (slot 0x30). Returns the
     * back buffer the call writes when its HRESULT is 0, else NULL. */
    void *InnerBackBuffer();
    uint32_t InnerGetRgbBitCount(uint32_t *out);                                 /* 0x18C04CD0, ret 4: slot 0x54 */
    uint32_t InnerGetSize(int32_t *width, int32_t *height);                      /* 0x18C04D10, ret 8: slot 0x58 */
    uint32_t FillSurface(void *fx);                                              /* 0x18C04D40, ret 4: Blt, slot 0x14 */
    uint32_t FillRect(int32_t left, int32_t top, int32_t right, int32_t bottom,
                      void *fx);                                                 /* 0x18C04DA0, ret 0x14: Blt, slot 0x14 */
    uint32_t InnerGetDC(HDC *dc);                                                /* 0x18C04E10, ret 4: slot 0x44 */
    uint32_t InnerReleaseDC(HDC dc);                                             /* 0x18C04E40, ret 4: slot 0x68 */
    uint32_t InnerLock(uint32_t *pitch, uint32_t *bits);                         /* 0x18C04E60, ret 0xC: slot 0x64 */
    uint32_t InnerUnlock();                                                      /* 0x18C04EB0, ret 0: slot 0x80 */
    uint32_t InnerIsLost();                                                      /* 0x18C04EC0, ret 0: slot 0x60 */
    uint32_t InnerRestore();                                                     /* 0x18C04ED0, ret 0: slot 0x6C */
    uint32_t InnerRelease();                                                     /* 0x18C04EE0, ret 0: slot 0x08 */
};

static_assert(offsetof(GfxSurface, vtable) == 0x00, "GfxSurface::vtable");
static_assert(offsetof(GfxSurface, inner) == 0x08, "GfxSurface::inner");

/* hook entries of the methods above (the original conventions: thiscall, the ret N of each original) */
uint32_t CC_THISCALL S4R_GfxSurface_InnerSetClipper(GfxSurface *self, void *clipper);
uint32_t CC_THISCALL S4R_GfxSurface_InnerSetColorKey(GfxSurface *self, uint32_t flags, void *colourKey);
uint32_t CC_THISCALL S4R_GfxSurface_InitSolidFills(GfxSurface *self, uint8_t *is555);
void *CC_THISCALL S4R_GfxSurface_InnerBackBuffer(GfxSurface *self);
uint32_t CC_THISCALL S4R_GfxSurface_InnerGetRgbBitCount(GfxSurface *self, uint32_t *out);
uint32_t CC_THISCALL S4R_GfxSurface_InnerGetSize(GfxSurface *self, int32_t *width, int32_t *height);
uint32_t CC_THISCALL S4R_GfxSurface_FillSurface(GfxSurface *self, void *fx);
uint32_t CC_THISCALL S4R_GfxSurface_FillRect(GfxSurface *self, int32_t left, int32_t top, int32_t right,
                                             int32_t bottom, void *fx);
uint32_t CC_THISCALL S4R_GfxSurface_InnerGetDC(GfxSurface *self, HDC *dc);
uint32_t CC_THISCALL S4R_GfxSurface_InnerReleaseDC(GfxSurface *self, HDC dc);
uint32_t CC_THISCALL S4R_GfxSurface_InnerLock(GfxSurface *self, uint32_t *pitch, uint32_t *bits, uint32_t unused);
uint32_t CC_THISCALL S4R_GfxSurface_InnerUnlock(GfxSurface *self);
uint32_t CC_THISCALL S4R_GfxSurface_InnerIsLost(GfxSurface *self);
uint32_t CC_THISCALL S4R_GfxSurface_InnerRestore(GfxSurface *self);
uint32_t CC_THISCALL S4R_GfxSurface_InnerRelease(GfxSurface *self);

} // namespace engine::gfxengine

#endif

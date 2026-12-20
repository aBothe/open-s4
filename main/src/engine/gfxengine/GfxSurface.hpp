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
        uint32_t (CC_THISCALL *Create)(GfxSurface *self, void *target, uint32_t w, uint32_t h, uint32_t a4, uint32_t a5,
                                       uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10); /* 0x2C (guess: create the surface on target) */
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
};

static_assert(offsetof(GfxSurface, vtable) == 0x00, "GfxSurface::vtable");
static_assert(offsetof(GfxSurface, inner) == 0x08, "GfxSurface::inner");

} // namespace engine::gfxengine

#endif

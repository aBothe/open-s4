/*
 * GfxRenderTarget.hpp - the render target that GfxEngine keeps at GfxDevice +0x34 on the non-NT4 path (its name is an
 * invention: the original has no class for it). The NT4 path passes the DirectDraw object as the create target where this
 * path passes this object, so the object is the target that the surface wrappers are created on.
 *
 * What is known (from the calls, not from the original's code):
 * - the surface wrappers' Create (wrapper slot 0x2C) takes it as the target;
 * - slot 8 (0x20) is called with (flags 2, null, null, callback 0x18C100A0), the arguments of EnumDisplayModes;
 * - it is released by GfxDevice's cleanup through IUnknown::Release (slot 2, 0x08).
 * Unknown: whether it is an IDirectDraw7 (the NT4 path's object has the same role) or another interface. Slots 0..1 and
 * 3..7 are placeholders; each named slot is pinned by a static_assert.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXRENDERTARGET_HPP
#define S4R_ENGINE_GFXENGINE_GFXRENDERTARGET_HPP

#include "msvc6.h"
#include <stddef.h>

namespace engine::gfxengine {

struct GfxRenderTarget {
    struct VTable {
        void *slot0To1[2];        /* QueryInterface, AddRef (not called by the rebuild) */
        uint32_t (CC_STDCALL *Release)(GfxRenderTarget *self);                     /* 2, 0x08 */
        void *slot3To7[5];        /* not called by the rebuild */
        uint32_t (CC_STDCALL *EnumModes)(GfxRenderTarget *self, uint32_t flags, void *a, void *b, void *callback); /* 8, 0x20 (stdcall: the object is pushed, 0x18C0FE19) */
    };
    static_assert(offsetof(VTable, Release) == 2 * sizeof(void *), "GfxRenderTarget::Release is slot 2");
    static_assert(offsetof(VTable, EnumModes) == 8 * sizeof(void *), "GfxRenderTarget::EnumModes is slot 8");

    const VTable *vtable;         /* +0x00 */
};

static_assert(offsetof(GfxRenderTarget, vtable) == 0, "the vtable pointer is the first field of a COM-like object");

} // namespace engine::gfxengine

#endif

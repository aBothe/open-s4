/*
 * IDirectDraw7.hpp - the IDirectDraw7 interface as the rebuild calls it: the vtable slots used by GfxDevice (each pinned to
 * its slot by a static_assert; the slot numbers follow the public interface order) and the calls through them.
 * Written for this repository from the public interface order, not copied from the DirectX SDK.
 * Methods are __stdcall with the object as the first argument, as the original calls them.
 *
 * Evidence: GfxDevice.cpp and GfxDevice_InitCommon.cpp call slots 0x10, 0x20, 0x2C, 0x50 and 0x54 on the object at
 * GfxDevice::dd (+0x04); RebuiltGfxEngine.cpp calls 0x20 (EnumDisplayModes) with the callback 0x18C10180.
 */
#ifndef S4R_ENGINE_DIRECTX_IDIRECTDRAW7_HPP
#define S4R_ENGINE_DIRECTX_IDIRECTDRAW7_HPP

#include "msvc6.h"
#include <stddef.h>

namespace engine::directx {

struct IDirectDraw7 {
    struct VTable {
        void *slot0To3[4];        /* QueryInterface, AddRef, Release, Compact */
        long (CC_STDCALL *CreateClipper)(IDirectDraw7 *self, uint32_t flags, void **clipper, void *outer); /* 4, 0x10 */
        void *slot5To7[3];        /* CreatePalette, CreateSurface, DuplicateSurface */
        long (CC_STDCALL *EnumDisplayModes)(IDirectDraw7 *self, uint32_t flags, void *surfaceDesc, void *context,
                                            void *callback);            /* 8, 0x20 */
        void *slot9To10[2];       /* EnumSurfaces, FlipToGDISurface */
        long (CC_STDCALL *GetCaps)(IDirectDraw7 *self, void *caps, void *helCaps);                      /* 11, 0x2C */
        void *slot12To19[8];      /* GetDisplayMode .. RestoreDisplayMode (not called by the rebuild) */
        long (CC_STDCALL *SetCooperativeLevel)(IDirectDraw7 *self, void *hwnd, uint32_t flags);        /* 20, 0x50 */
        long (CC_STDCALL *SetDisplayMode)(IDirectDraw7 *self, uint32_t width, uint32_t height, uint32_t bpp); /* 21, 0x54 */
    };
    static_assert(offsetof(VTable, CreateClipper) == 4 * sizeof(void *), "IDirectDraw7::CreateClipper is slot 4");
    static_assert(offsetof(VTable, EnumDisplayModes) == 8 * sizeof(void *), "IDirectDraw7::EnumDisplayModes is slot 8");
    static_assert(offsetof(VTable, GetCaps) == 11 * sizeof(void *), "IDirectDraw7::GetCaps is slot 11");
    static_assert(offsetof(VTable, SetCooperativeLevel) == 20 * sizeof(void *), "IDirectDraw7::SetCooperativeLevel is slot 20");
    static_assert(offsetof(VTable, SetDisplayMode) == 21 * sizeof(void *), "IDirectDraw7::SetDisplayMode is slot 21");

    const VTable *vtable;         /* +0x00 */
};

static_assert(offsetof(IDirectDraw7, vtable) == 0, "the vtable pointer is the first field of a COM object");

} // namespace engine::directx

#endif

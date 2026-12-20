/*
 * IDirectDrawSurface7.hpp - the IDirectDrawSurface7 interface as the rebuild uses it. Only the slots the rebuild calls
 * are declared (each pinned by a static_assert); the rest are placeholders. Public interface order, not the SDK's text.
 * Evidence: GfxDevice.cpp releases GfxDevice::surface10 and surface14 through IUnknown::Release (slot 2, 0x08).
 */
#ifndef S4R_ENGINE_DIRECTX_IDIRECTDRAWSURFACE7_HPP
#define S4R_ENGINE_DIRECTX_IDIRECTDRAWSURFACE7_HPP

#include "msvc6.h"
#include <stddef.h>

namespace engine::directx {

struct IDirectDrawSurface7 {
    struct VTable {
        void *slot0To1[2];        /* QueryInterface, AddRef */
        uint32_t (CC_STDCALL *Release)(IDirectDrawSurface7 *self);   /* 2, 0x08 (IUnknown::Release) */
        void *slot3To31[29];      /* the rest of the interface (not called by the rebuild yet) */
    };
    static_assert(offsetof(VTable, Release) == 2 * sizeof(void *), "IDirectDrawSurface7::Release is slot 2");

    const VTable *vtable;         /* +0x00 */
};

static_assert(offsetof(IDirectDrawSurface7, vtable) == 0, "the vtable pointer is the first field of a COM object");

} // namespace engine::directx

#endif

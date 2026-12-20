/*
 * IDirectDrawClipper.hpp - the IDirectDrawClipper interface as the rebuild calls it (slot 8, SetHWnd, at 0x20).
 * Evidence: GfxDevice_InitCommon.cpp creates the clipper with IDirectDraw7::CreateClipper and calls SetHWnd(0, hwnd)
 * through slot 0x20 on GfxDevice::primaryClipper.
 */
#ifndef S4R_ENGINE_DIRECTX_IDIRECTDRAWCLIPPER_HPP
#define S4R_ENGINE_DIRECTX_IDIRECTDRAWCLIPPER_HPP

#include "msvc6.h"
#include <stddef.h>

namespace engine::directx {

struct IDirectDrawClipper {
    struct VTable {
        void *slot0To7[8];        /* QueryInterface .. SetClipList (not called by the rebuild) */
        long (CC_STDCALL *SetHWnd)(IDirectDrawClipper *self, uint32_t flags, void *hwnd); /* 8, 0x20 */
    };
    static_assert(offsetof(VTable, SetHWnd) == 8 * sizeof(void *), "IDirectDrawClipper::SetHWnd is slot 8");

    const VTable *vtable;         /* +0x00 */
};

static_assert(offsetof(IDirectDrawClipper, vtable) == 0, "the vtable pointer is the first field of a COM object");

} // namespace engine::directx

#endif

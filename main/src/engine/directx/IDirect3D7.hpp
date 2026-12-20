/*
 * IDirect3D7.hpp - the IDirect3D7 interface (Direct3D 7) as the rebuild calls it: the vtable with its function
 * declarations, each pinned to its slot by a static_assert, and the calls through it.
 *
 * Written for this repository from the public interface order, not copied from the DirectX SDK: the SDK's EULA
 * allows redistributing only the files of its redist list. The rebuild gets the object by QueryInterface on IDirectDraw
 * with kIid (the engine queries it in device setup). Methods are __stdcall with the object as the first argument.
 */
#ifndef S4R_ENGINE_DIRECTX_ID3D7_HPP
#define S4R_ENGINE_DIRECTX_ID3D7_HPP

#include "msvc6.h"
#include <stddef.h>

namespace engine::directx {

struct IDirect3D7 {
    /* IID_IDirect3D7 = {F5049E77-4861-11D2-A407-00A0C90629A8}, the constant at 0x18C353D8 of GfxEngine.dll */
    static constexpr uint8_t kIid[16] = {0x77, 0x9E, 0x04, 0xF5, 0x61, 0x48, 0xD2, 0x11,
                                         0xA4, 0x07, 0x00, 0xA0, 0xC9, 0x06, 0x29, 0xA8};

    struct VTable {
        void *slot0To3[4];   /* QueryInterface, AddRef, Release, EnumDevices */
        long (CC_STDCALL *CreateDevice)(IDirect3D7 *self, const void *deviceIid, void *renderTarget, void **device); /* 4 */
        void *slot5To7[3];   /* CreateVertexBuffer, EnumZBufferFormats, EvictManagedTextures */
    };
    static_assert(offsetof(VTable, CreateDevice) == 4 * sizeof(void *), "IDirect3D7::CreateDevice is slot 4");

    const VTable *vtable;    /* +0x00 */

    long CreateDevice(const void *deviceIid, void *renderTarget, void **device)
    {
        return vtable->CreateDevice(this, deviceIid, renderTarget, device);
    }
};

static_assert(offsetof(IDirect3D7, vtable) == 0, "the vtable pointer is the first field of a COM object");

} // namespace engine::directx

#endif

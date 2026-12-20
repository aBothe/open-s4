/*
 * IDirect3D7.hpp - the vtable layout of IDirect3D7 (Direct3D 7), as far as the rebuild calls it.
 *
 * Written for this repository from the public interface order (the slot numbers of the documented COM interface),
 * not copied from the DirectX SDK: the SDK's EULA allows redistributing only the files of its redist list.
 * The rebuild gets the object by QueryInterface on IDirectDraw with kIid (the engine queries it in device setup).
 *
 * Slot order: QueryInterface 0, AddRef 1, Release 2, EnumDevices 3, CreateDevice 4, CreateVertexBuffer 5,
 * EnumZBufferFormats 6, EvictManagedTextures 7.
 */
#ifndef S4R_ENGINE_DIRECTX_ID3D7_HPP
#define S4R_ENGINE_DIRECTX_ID3D7_HPP

#include "msvc6.h"

namespace engine::directx {

struct IDirect3D7 {
    /* IID_IDirect3D7 = {F5049E77-4861-11D2-A407-00A0C90629A8}, the constant at 0x18C353D8 of GfxEngine.dll */
    static constexpr uint8_t kIid[16] = {0x77, 0x9E, 0x04, 0xF5, 0x61, 0x48, 0xD2, 0x11,
                                         0xA4, 0x07, 0x00, 0xA0, 0xC9, 0x06, 0x29, 0xA8};

    static constexpr uint32_t kSlotCreateDevice = 4;
};

} // namespace engine::directx

#endif

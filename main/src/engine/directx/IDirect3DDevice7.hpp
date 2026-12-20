/*
 * IDirect3DDevice7.hpp - the vtable slots of IDirect3DDevice7 that the rebuild and the timing shim use.
 *
 * Written for this repository from the public interface order, not copied from the DirectX SDK (see IDirect3D7.hpp).
 * Full order: QueryInterface 0, AddRef 1, Release 2, GetCaps 3, EnumTextureFormats 4, BeginScene 5, EndScene 6,
 * GetDirect3D 7, SetRenderTarget 8, GetRenderTarget 9, Clear 10, SetTransform 11, GetTransform 12, SetViewport 13,
 * MultiplyTransform 14, GetViewport 15, SetMaterial 16, GetMaterial 17, SetLight 18, GetLight 19, SetRenderState 20,
 * GetRenderState 21, BeginStateBlock 22, EndStateBlock 23, PreLoad 24, DrawPrimitive 25, DrawIndexedPrimitive 26,
 * SetClipStatus 27, GetClipStatus 28, DrawPrimitiveStrided 29, DrawIndexedPrimitiveStrided 30, DrawPrimitiveVB 31,
 * DrawIndexedPrimitiveVB 32, ComputeSphereVisibility 33, GetTexture 34, SetTexture 35.
 */
#ifndef S4R_ENGINE_DIRECTX_ID3DDEVICE7_HPP
#define S4R_ENGINE_DIRECTX_ID3DDEVICE7_HPP

#include "msvc6.h"

namespace engine::directx {

struct IDirect3DDevice7 {
    static constexpr uint32_t kSlotBeginScene = 5;
    static constexpr uint32_t kSlotEndScene = 6;
    static constexpr uint32_t kSlotSetRenderTarget = 8;
    static constexpr uint32_t kSlotClear = 10;
    static constexpr uint32_t kSlotSetViewport = 13;
    static constexpr uint32_t kSlotSetRenderState = 20;
    static constexpr uint32_t kSlotDrawPrimitive = 25;
    static constexpr uint32_t kSlotSetTexture = 35;
};

} // namespace engine::directx

#endif

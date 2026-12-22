/*
 * IDirect3DDevice7.hpp - the IDirect3DDevice7 interface (Direct3D 7) as the rebuild and the timing shim call it: the
 * vtable with its function declarations, each pinned to its slot by a static_assert, and the calls through it.
 *
 * Written for this repository from the public interface order, not copied from the DirectX SDK (see IDirect3D7.hpp).
 * Methods are __stdcall with the object as the first argument. Slots that are not called are kept as placeholders so
 * the declared slots stay at their offsets. Surfaces are passed as void * (IDirectDrawSurface7 is not declared here).
 */
#ifndef S4R_ENGINE_DIRECTX_ID3DDEVICE7_HPP
#define S4R_ENGINE_DIRECTX_ID3DDEVICE7_HPP

#include "msvc6.h"
#include "engine/directx/D3DViewport7.hpp"
#include <stddef.h>

namespace engine::directx {

struct IDirect3DDevice7 {
    struct VTable {
        void *slot0To4[5];   /* QueryInterface, AddRef, Release, GetCaps, EnumTextureFormats */
        long (CC_STDCALL *BeginScene)(IDirect3DDevice7 *self);                                       /* 5 */
        long (CC_STDCALL *EndScene)(IDirect3DDevice7 *self);                                         /* 6 */
        void *slot7;         /* GetDirect3D */
        long (CC_STDCALL *SetRenderTarget)(IDirect3DDevice7 *self, void *surface, uint32_t flags);   /* 8 */
        long (CC_STDCALL *GetRenderTarget)(IDirect3DDevice7 *self, void **surface);                  /* 9 */
        long (CC_STDCALL *Clear)(IDirect3DDevice7 *self, uint32_t count, const void *rects,
                                 uint32_t flags, uint32_t color, float z, uint32_t stencil);         /* 10 */
        void *slot11To12[2]; /* SetTransform, GetTransform */
        long (CC_STDCALL *SetViewport)(IDirect3DDevice7 *self, const D3DViewport7 *viewport);       /* 13 */
        void *slot14To19[6]; /* MultiplyTransform .. GetLight */
        long (CC_STDCALL *SetRenderState)(IDirect3DDevice7 *self, uint32_t state, uint32_t value);  /* 20 */
        void *slot21To24[4]; /* GetRenderState, BeginStateBlock, EndStateBlock, PreLoad */
        long (CC_STDCALL *DrawPrimitive)(IDirect3DDevice7 *self, uint32_t primitiveType, uint32_t fvf,
                                         const void *vertices, uint32_t vertexCount, uint32_t flags);  /* 25 */
        void *slot26To34[9]; /* DrawIndexedPrimitive .. GetTexture */
        long (CC_STDCALL *SetTexture)(IDirect3DDevice7 *self, uint32_t stage, void *texture);       /* 35 */
    };
    static_assert(offsetof(VTable, BeginScene) == 5 * sizeof(void *), "IDirect3DDevice7::BeginScene is slot 5");
    static_assert(offsetof(VTable, EndScene) == 6 * sizeof(void *), "IDirect3DDevice7::EndScene is slot 6");
    static_assert(offsetof(VTable, SetRenderTarget) == 8 * sizeof(void *), "IDirect3DDevice7::SetRenderTarget is slot 8");
    static_assert(offsetof(VTable, GetRenderTarget) == 9 * sizeof(void *), "IDirect3DDevice7::GetRenderTarget is slot 9");
    static_assert(offsetof(VTable, Clear) == 10 * sizeof(void *), "IDirect3DDevice7::Clear is slot 10");
    static_assert(offsetof(VTable, SetViewport) == 13 * sizeof(void *), "IDirect3DDevice7::SetViewport is slot 13");
    static_assert(offsetof(VTable, SetRenderState) == 20 * sizeof(void *), "IDirect3DDevice7::SetRenderState is slot 20");
    static_assert(offsetof(VTable, DrawPrimitive) == 25 * sizeof(void *), "IDirect3DDevice7::DrawPrimitive is slot 25");
    static_assert(offsetof(VTable, SetTexture) == 35 * sizeof(void *), "IDirect3DDevice7::SetTexture is slot 35");

    const VTable *vtable;    /* +0x00 */

    long BeginScene() { return vtable->BeginScene(this); }
    long EndScene() { return vtable->EndScene(this); }
    long SetRenderTarget(void *surface, uint32_t flags) { return vtable->SetRenderTarget(this, surface, flags); }
    long GetRenderTarget(void **surface) { return vtable->GetRenderTarget(this, surface); }
    long Clear(uint32_t count, const void *rects, uint32_t flags, uint32_t color, float z, uint32_t stencil)
    {
        return vtable->Clear(this, count, rects, flags, color, z, stencil);
    }
    long SetViewport(const D3DViewport7 *viewport) { return vtable->SetViewport(this, viewport); }
    long SetRenderState(uint32_t state, uint32_t value) { return vtable->SetRenderState(this, state, value); }
    long DrawPrimitive(uint32_t primitiveType, uint32_t fvf, const void *vertices, uint32_t vertexCount, uint32_t flags)
    {
        return vtable->DrawPrimitive(this, primitiveType, fvf, vertices, vertexCount, flags);
    }
    long SetTexture(uint32_t stage, void *texture) { return vtable->SetTexture(this, stage, texture); }
};

static_assert(offsetof(IDirect3DDevice7, vtable) == 0, "the vtable pointer is the first field of a COM object");

} // namespace engine::directx

#endif

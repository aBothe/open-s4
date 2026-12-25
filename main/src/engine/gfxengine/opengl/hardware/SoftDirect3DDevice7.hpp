/*
 * SoftDirect3DDevice7.hpp - SoftDirect3DDevice7: the IDirect3DDevice7 of the OpenGL backend, with the part the engine
 * uses: textured triangle lists of transformed vertices into one surface, a few render states, and Load. No original
 * counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_HARDWARE_SOFTDIRECT3DDEVICE7_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_HARDWARE_SOFTDIRECT3DDEVICE7_HPP

#include <windows.h>
#include <ddraw.h>
#include <d3d.h>

namespace engine::gfxengine::opengl {

class SoftSurface;

class SoftDirect3DDevice7 final : public IDirect3DDevice7 {
public:
    explicit SoftDirect3DDevice7(SoftSurface *renderTarget);

    HRESULT WINAPI QueryInterface(REFIID riid, void** ppvObject) override;
    ULONG WINAPI AddRef() override;
    ULONG WINAPI Release() override;
    HRESULT WINAPI GetCaps(D3DDEVICEDESC7 *desc) override;
    HRESULT WINAPI EnumTextureFormats(LPD3DENUMPIXELFORMATSCALLBACK cb, void *ctx) override;
    HRESULT WINAPI BeginScene() override;
    HRESULT WINAPI EndScene() override;
    HRESULT WINAPI GetDirect3D(IDirect3D7 **d3d) override;
    HRESULT WINAPI SetRenderTarget(IDirectDrawSurface7 *surface, DWORD flags) override;
    HRESULT WINAPI GetRenderTarget(IDirectDrawSurface7 **surface) override;
    HRESULT WINAPI Clear(DWORD count, D3DRECT *rects, DWORD flags, D3DCOLOR color, D3DVALUE z, DWORD stencil) override;
    HRESULT WINAPI SetTransform(D3DTRANSFORMSTATETYPE state, D3DMATRIX *matrix) override;
    HRESULT WINAPI GetTransform(D3DTRANSFORMSTATETYPE state, D3DMATRIX *matrix) override;
    HRESULT WINAPI SetViewport(D3DVIEWPORT7 *data) override;
    HRESULT WINAPI MultiplyTransform(D3DTRANSFORMSTATETYPE state, D3DMATRIX *matrix) override;
    HRESULT WINAPI GetViewport(D3DVIEWPORT7 *data) override;
    HRESULT WINAPI SetMaterial(D3DMATERIAL7 *data) override;
    HRESULT WINAPI GetMaterial(D3DMATERIAL7 *data) override;
    HRESULT WINAPI SetLight(DWORD idx, D3DLIGHT7 *data) override;
    HRESULT WINAPI GetLight(DWORD idx, D3DLIGHT7 *data) override;
    HRESULT WINAPI SetRenderState(D3DRENDERSTATETYPE dwRenderStateType, DWORD dwRenderState) override;
    HRESULT WINAPI GetRenderState(D3DRENDERSTATETYPE dwRenderStateType, LPDWORD lpdwRenderState) override;
    HRESULT WINAPI BeginStateBlock() override;
    HRESULT WINAPI EndStateBlock(LPDWORD lpdwBlockHandle) override;
    HRESULT WINAPI PreLoad(IDirectDrawSurface7 *surface) override;
    HRESULT WINAPI DrawPrimitive(D3DPRIMITIVETYPE primitive_type, DWORD fvf, void *vertices, DWORD vertex_count, DWORD flags) override;
    HRESULT WINAPI DrawIndexedPrimitive(D3DPRIMITIVETYPE primitive_type, DWORD fvf, void *vertices, DWORD vertex_count, WORD *indices, DWORD index_count, DWORD flags) override;
    HRESULT WINAPI SetClipStatus(D3DCLIPSTATUS *clip_status) override;
    HRESULT WINAPI GetClipStatus(D3DCLIPSTATUS *clip_status) override;
    HRESULT WINAPI DrawPrimitiveStrided(D3DPRIMITIVETYPE primitive_type, DWORD fvf, D3DDRAWPRIMITIVESTRIDEDDATA *strided_data, DWORD vertex_count, DWORD flags) override;
    HRESULT WINAPI DrawIndexedPrimitiveStrided(D3DPRIMITIVETYPE primitive_type, DWORD fvf, D3DDRAWPRIMITIVESTRIDEDDATA *strided_data, DWORD vertex_count, WORD *indices, DWORD index_count, DWORD flags) override;
    HRESULT WINAPI DrawPrimitiveVB(D3DPRIMITIVETYPE primitive_type, IDirect3DVertexBuffer7 *vb, DWORD start_vertex, DWORD vertex_count, DWORD flags) override;
    HRESULT WINAPI DrawIndexedPrimitiveVB(D3DPRIMITIVETYPE primitive_type, IDirect3DVertexBuffer7 *vb, DWORD start_vertex, DWORD vertex_count, WORD *indices, DWORD index_count, DWORD flags) override;
    HRESULT WINAPI ComputeSphereVisibility(D3DVECTOR *centers, D3DVALUE *radii, DWORD sphere_count, DWORD flags, DWORD *ret) override;
    HRESULT WINAPI GetTexture(DWORD stage, IDirectDrawSurface7 **surface) override;
    HRESULT WINAPI SetTexture(DWORD stage, IDirectDrawSurface7 *surface) override;
    HRESULT WINAPI GetTextureStageState(DWORD dwStage,D3DTEXTURESTAGESTATETYPE d3dTexStageStateType,LPDWORD lpdwState) override;
    HRESULT WINAPI SetTextureStageState(DWORD dwStage,D3DTEXTURESTAGESTATETYPE d3dTexStageStateType,DWORD dwState) override;
    HRESULT WINAPI ValidateDevice(LPDWORD lpdwPasses) override;
    HRESULT WINAPI ApplyStateBlock(DWORD dwBlockHandle) override;
    HRESULT WINAPI CaptureStateBlock(DWORD dwBlockHandle) override;
    HRESULT WINAPI DeleteStateBlock(DWORD dwBlockHandle) override;
    HRESULT WINAPI CreateStateBlock(D3DSTATEBLOCKTYPE d3dsbType,LPDWORD lpdwBlockHandle) override;
    HRESULT WINAPI Load(IDirectDrawSurface7 *dst_surface, POINT *dst_point, IDirectDrawSurface7 *src_surface, RECT *src_rect, DWORD flags) override;
    HRESULT WINAPI LightEnable(DWORD dwLightIndex,WINBOOL bEnable) override;
    HRESULT WINAPI GetLightEnable(DWORD dwLightIndex,WINBOOL *pbEnable) override;
    HRESULT WINAPI SetClipPlane(DWORD dwIndex,D3DVALUE *pPlaneEquation) override;
    HRESULT WINAPI GetClipPlane(DWORD dwIndex,D3DVALUE *pPlaneEquation) override;
    HRESULT WINAPI GetInfo(DWORD info_id, void *info, DWORD info_size) override;

private:
    ULONG references = 1;
    SoftSurface *target;
    SoftSurface *texture = NULL; /* stage 0 */
    D3DVIEWPORT7 viewport = {};
    DWORD sourceBlend = D3DBLEND_ONE;
    DWORD destBlend = D3DBLEND_ZERO;
    bool blend = false;
    bool specular = false;
    bool wrap = true;
    bool linearMag = false;
    bool linearMin = false;
};

} // namespace engine::gfxengine::opengl

#endif

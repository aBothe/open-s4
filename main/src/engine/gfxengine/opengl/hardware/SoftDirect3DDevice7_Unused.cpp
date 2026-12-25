/* SoftDirect3DDevice7_Unused.cpp - the methods of SoftDirect3DDevice7 that the engine does not call. */
#include "engine/gfxengine/opengl/hardware/SoftDirect3DDevice7.hpp"

namespace engine::gfxengine::opengl {

HRESULT WINAPI SoftDirect3DDevice7::GetDirect3D(IDirect3D7 **) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::SetRenderTarget(IDirectDrawSurface7 *, DWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::Clear(DWORD, D3DRECT *, DWORD, D3DCOLOR, D3DVALUE, DWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::SetTransform(D3DTRANSFORMSTATETYPE, D3DMATRIX *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::GetTransform(D3DTRANSFORMSTATETYPE, D3DMATRIX *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::MultiplyTransform(D3DTRANSFORMSTATETYPE, D3DMATRIX *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::GetViewport(D3DVIEWPORT7 *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::SetMaterial(D3DMATERIAL7 *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::GetMaterial(D3DMATERIAL7 *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::SetLight(DWORD, D3DLIGHT7 *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::GetLight(DWORD, D3DLIGHT7 *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::GetRenderState(D3DRENDERSTATETYPE, LPDWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::BeginStateBlock() { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::EndStateBlock(LPDWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::PreLoad(IDirectDrawSurface7 *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::DrawIndexedPrimitive(D3DPRIMITIVETYPE, DWORD, void *, DWORD, WORD *, DWORD, DWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::SetClipStatus(D3DCLIPSTATUS *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::GetClipStatus(D3DCLIPSTATUS *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::DrawPrimitiveStrided(D3DPRIMITIVETYPE, DWORD, D3DDRAWPRIMITIVESTRIDEDDATA *, DWORD, DWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::DrawIndexedPrimitiveStrided(D3DPRIMITIVETYPE, DWORD, D3DDRAWPRIMITIVESTRIDEDDATA *, DWORD, WORD *, DWORD, DWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::DrawPrimitiveVB(D3DPRIMITIVETYPE, IDirect3DVertexBuffer7 *, DWORD, DWORD, DWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::DrawIndexedPrimitiveVB(D3DPRIMITIVETYPE, IDirect3DVertexBuffer7 *, DWORD, DWORD, WORD *, DWORD, DWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::ComputeSphereVisibility(D3DVECTOR *, D3DVALUE *, DWORD, DWORD, DWORD *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::GetTexture(DWORD, IDirectDrawSurface7 **) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::GetTextureStageState(DWORD, D3DTEXTURESTAGESTATETYPE, LPDWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::ValidateDevice(LPDWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::ApplyStateBlock(DWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::CaptureStateBlock(DWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::DeleteStateBlock(DWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::CreateStateBlock(D3DSTATEBLOCKTYPE, LPDWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::LightEnable(DWORD, WINBOOL) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::GetLightEnable(DWORD, WINBOOL *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::SetClipPlane(DWORD, D3DVALUE *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::GetClipPlane(DWORD, D3DVALUE *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3DDevice7::GetInfo(DWORD, void *, DWORD) { return E_NOTIMPL; }

} // namespace engine::gfxengine::opengl

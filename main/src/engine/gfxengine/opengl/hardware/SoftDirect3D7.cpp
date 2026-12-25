/* SoftDirect3D7.cpp - see SoftDirect3D7.hpp. */
#include "engine/gfxengine/opengl/hardware/SoftDirect3D7.hpp"
#include "engine/gfxengine/opengl/ddraw/SoftSurface.hpp"
#include "engine/gfxengine/opengl/hardware/SoftDirect3DDevice7.hpp"

namespace engine::gfxengine::opengl {

HRESULT WINAPI SoftDirect3D7::QueryInterface(REFIID, void **out)
{
    *out = NULL;
    return E_NOINTERFACE;
}

ULONG WINAPI SoftDirect3D7::AddRef() { return ++references; }

ULONG WINAPI SoftDirect3D7::Release()
{
    const ULONG left = --references;
    if (left == 0)
        delete this;
    return left;
}

HRESULT WINAPI SoftDirect3D7::CreateDevice(REFCLSID, IDirectDrawSurface7 *target, IDirect3DDevice7 **device)
{
    *device = new SoftDirect3DDevice7(static_cast<SoftSurface *>(target));
    return D3D_OK;
}

/* not used by the engine */
HRESULT WINAPI SoftDirect3D7::EnumDevices(LPD3DENUMDEVICESCALLBACK7, void *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3D7::CreateVertexBuffer(D3DVERTEXBUFFERDESC *, IDirect3DVertexBuffer7 **, DWORD) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3D7::EnumZBufferFormats(REFCLSID, LPD3DENUMPIXELFORMATSCALLBACK, void *) { return E_NOTIMPL; }
HRESULT WINAPI SoftDirect3D7::EvictManagedTextures() { return D3D_OK; }

} // namespace engine::gfxengine::opengl

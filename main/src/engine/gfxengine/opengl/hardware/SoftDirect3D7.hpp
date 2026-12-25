/*
 * SoftDirect3D7.hpp - SoftDirect3D7: the IDirect3D7 of the OpenGL backend. It only creates devices. No original
 * counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_HARDWARE_SOFTDIRECT3D7_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_HARDWARE_SOFTDIRECT3D7_HPP

#include <windows.h>
#include <ddraw.h>
#include <d3d.h>

namespace engine::gfxengine::opengl {

class SoftDirect3D7 final : public IDirect3D7 {
public:
    HRESULT WINAPI QueryInterface(REFIID, void **) override;
    ULONG WINAPI AddRef() override;
    ULONG WINAPI Release() override;
    HRESULT WINAPI EnumDevices(LPD3DENUMDEVICESCALLBACK7, void *) override;
    HRESULT WINAPI CreateDevice(REFCLSID, IDirectDrawSurface7 *, IDirect3DDevice7 **) override;
    HRESULT WINAPI CreateVertexBuffer(D3DVERTEXBUFFERDESC *, IDirect3DVertexBuffer7 **, DWORD) override;
    HRESULT WINAPI EnumZBufferFormats(REFCLSID, LPD3DENUMPIXELFORMATSCALLBACK, void *) override;
    HRESULT WINAPI EvictManagedTextures() override;

private:
    ULONG references = 1;
};

} // namespace engine::gfxengine::opengl

#endif

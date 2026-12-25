/*
 * SoftDirectDraw.hpp - SoftDirectDraw: the older IDirectDraw of the software DirectDraw (the engine's probe and its
 * "Interface 3" path), on top of a SoftDirectDraw7. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_DDRAW_SOFTDIRECTDRAW_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_DDRAW_SOFTDIRECTDRAW_HPP

#include <windows.h>
#include <ddraw.h>

namespace engine::gfxengine::opengl {

class SoftDirectDraw7;

class SoftDirectDraw final : public IDirectDraw {
public:
    SoftDirectDraw();

    HRESULT WINAPI QueryInterface(REFIID, LPVOID *) override;
    ULONG WINAPI AddRef() override;
    ULONG WINAPI Release() override;
    HRESULT WINAPI Compact() override;
    HRESULT WINAPI CreateClipper(DWORD, LPDIRECTDRAWCLIPPER *, IUnknown *) override;
    HRESULT WINAPI CreatePalette(DWORD, LPPALETTEENTRY, LPDIRECTDRAWPALETTE *, IUnknown *) override;
    HRESULT WINAPI CreateSurface(LPDDSURFACEDESC, LPDIRECTDRAWSURFACE *, IUnknown *) override;
    HRESULT WINAPI DuplicateSurface(LPDIRECTDRAWSURFACE, LPDIRECTDRAWSURFACE *) override;
    HRESULT WINAPI EnumDisplayModes(DWORD, LPDDSURFACEDESC, LPVOID, LPDDENUMMODESCALLBACK) override;
    HRESULT WINAPI EnumSurfaces(DWORD, LPDDSURFACEDESC, LPVOID, LPDDENUMSURFACESCALLBACK) override;
    HRESULT WINAPI FlipToGDISurface() override;
    HRESULT WINAPI GetCaps(LPDDCAPS, LPDDCAPS) override;
    HRESULT WINAPI GetDisplayMode(LPDDSURFACEDESC) override;
    HRESULT WINAPI GetFourCCCodes(LPDWORD, LPDWORD) override;
    HRESULT WINAPI GetGDISurface(LPDIRECTDRAWSURFACE *) override;
    HRESULT WINAPI GetMonitorFrequency(LPDWORD) override;
    HRESULT WINAPI GetScanLine(LPDWORD) override;
    HRESULT WINAPI GetVerticalBlankStatus(LPBOOL) override;
    HRESULT WINAPI Initialize(GUID *) override;
    HRESULT WINAPI RestoreDisplayMode() override;
    HRESULT WINAPI SetCooperativeLevel(HWND, DWORD) override;
    HRESULT WINAPI SetDisplayMode(DWORD, DWORD, DWORD) override;
    HRESULT WINAPI WaitForVerticalBlank(DWORD, HANDLE) override;

private:
    ULONG references = 1;
    SoftDirectDraw7 *const newer;
};

} // namespace engine::gfxengine::opengl

#endif

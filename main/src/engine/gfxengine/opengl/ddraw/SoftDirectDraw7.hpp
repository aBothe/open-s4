/*
 * SoftDirectDraw7.hpp - SoftDirectDraw7: the IDirectDraw7 of the software DirectDraw. It offers IDirect3D7 only with
 * S4REBUILD_GLHW=1; without it the engine finds no hardware rendering and draws in software. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_DDRAW_SOFTDIRECTDRAW7_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_DDRAW_SOFTDIRECTDRAW7_HPP

#include <windows.h>
#include <ddraw.h>

namespace engine::gfxengine::opengl {

class SoftDirectDraw7 final : public IDirectDraw7 {
public:
    SoftDirectDraw7();

    HRESULT WINAPI QueryInterface(REFIID, LPVOID *) override;
    ULONG WINAPI AddRef() override;
    ULONG WINAPI Release() override;
    HRESULT WINAPI Compact() override;
    HRESULT WINAPI CreateClipper(DWORD, LPDIRECTDRAWCLIPPER *, IUnknown *) override;
    HRESULT WINAPI CreatePalette(DWORD, LPPALETTEENTRY, LPDIRECTDRAWPALETTE *, IUnknown *) override;
    HRESULT WINAPI CreateSurface(LPDDSURFACEDESC2, LPDIRECTDRAWSURFACE7 *, IUnknown *) override;
    HRESULT WINAPI DuplicateSurface(LPDIRECTDRAWSURFACE7, LPDIRECTDRAWSURFACE7 *) override;
    HRESULT WINAPI EnumDisplayModes(DWORD, LPDDSURFACEDESC2, LPVOID, LPDDENUMMODESCALLBACK2) override;
    HRESULT WINAPI EnumSurfaces(DWORD, LPDDSURFACEDESC2, LPVOID, LPDDENUMSURFACESCALLBACK7) override;
    HRESULT WINAPI FlipToGDISurface() override;
    HRESULT WINAPI GetCaps(LPDDCAPS, LPDDCAPS) override;
    HRESULT WINAPI GetDisplayMode(LPDDSURFACEDESC2) override;
    HRESULT WINAPI GetFourCCCodes(LPDWORD, LPDWORD) override;
    HRESULT WINAPI GetGDISurface(LPDIRECTDRAWSURFACE7 *) override;
    HRESULT WINAPI GetMonitorFrequency(LPDWORD) override;
    HRESULT WINAPI GetScanLine(LPDWORD) override;
    HRESULT WINAPI GetVerticalBlankStatus(LPBOOL) override;
    HRESULT WINAPI Initialize(GUID *) override;
    HRESULT WINAPI RestoreDisplayMode() override;
    HRESULT WINAPI SetCooperativeLevel(HWND, DWORD) override;
    HRESULT WINAPI SetDisplayMode(DWORD, DWORD, DWORD, DWORD, DWORD) override;
    HRESULT WINAPI WaitForVerticalBlank(DWORD, HANDLE) override;
    HRESULT WINAPI GetAvailableVidMem(LPDDSCAPS2, LPDWORD, LPDWORD) override;
    HRESULT WINAPI GetSurfaceFromDC(HDC, LPDIRECTDRAWSURFACE7 *) override;
    HRESULT WINAPI RestoreAllSurfaces() override;
    HRESULT WINAPI TestCooperativeLevel() override;
    HRESULT WINAPI GetDeviceIdentifier(LPDDDEVICEIDENTIFIER2, DWORD) override;
    HRESULT WINAPI StartModeTest(LPSIZE, DWORD, DWORD) override;
    HRESULT WINAPI EvaluateMode(DWORD, DWORD *) override;

private:
    ULONG references = 1;
};

} // namespace engine::gfxengine::opengl

#endif

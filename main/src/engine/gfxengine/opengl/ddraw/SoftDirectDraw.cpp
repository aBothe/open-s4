/* SoftDirectDraw.cpp - see SoftDirectDraw.hpp. */
#include "engine/gfxengine/opengl/ddraw/SoftDirectDraw.hpp"
#include <string.h>
#include "engine/gfxengine/opengl/ddraw/SoftDirectDraw7.hpp"

namespace engine::gfxengine::opengl {

SoftDirectDraw::SoftDirectDraw() : newer(new SoftDirectDraw7()) {}

HRESULT WINAPI SoftDirectDraw::QueryInterface(REFIID iid, LPVOID *out)
{
    return newer->QueryInterface(iid, out);
}

ULONG WINAPI SoftDirectDraw::AddRef() { return ++references; }

ULONG WINAPI SoftDirectDraw::Release()
{
    const ULONG left = --references;
    if (left == 0) {
        newer->Release();
        delete this;
    }
    return left;
}

HRESULT WINAPI SoftDirectDraw::CreateClipper(DWORD flags, LPDIRECTDRAWCLIPPER *out, IUnknown *outer)
{
    return newer->CreateClipper(flags, out, outer);
}

HRESULT WINAPI SoftDirectDraw::CreateSurface(LPDDSURFACEDESC desc, LPDIRECTDRAWSURFACE *out, IUnknown *outer)
{
    /* DDSURFACEDESC is the first 0x6C bytes of DDSURFACEDESC2; the surface's vtable starts as IDirectDrawSurface's */
    DDSURFACEDESC2 full = {};
    memcpy(&full, desc, sizeof *desc);
    return newer->CreateSurface(&full, reinterpret_cast<LPDIRECTDRAWSURFACE7 *>(out), outer);
}

HRESULT WINAPI SoftDirectDraw::EnumDisplayModes(DWORD flags, LPDDSURFACEDESC, LPVOID context,
                                                LPDDENUMMODESCALLBACK callback)
{
    /* the newer callback gets the longer description; the fields read lie in the common part */
    return newer->EnumDisplayModes(flags, NULL, context, reinterpret_cast<LPDDENUMMODESCALLBACK2>(callback));
}

HRESULT WINAPI SoftDirectDraw::GetCaps(LPDDCAPS driver, LPDDCAPS emulation) { return newer->GetCaps(driver, emulation); }

HRESULT WINAPI SoftDirectDraw::SetCooperativeLevel(HWND hwnd, DWORD flags)
{
    return newer->SetCooperativeLevel(hwnd, flags);
}

HRESULT WINAPI SoftDirectDraw::SetDisplayMode(DWORD width, DWORD height, DWORD bpp)
{
    return newer->SetDisplayMode(width, height, bpp, 0, 0);
}

HRESULT WINAPI SoftDirectDraw::Compact() { return DD_OK; }
HRESULT WINAPI SoftDirectDraw::FlipToGDISurface() { return DD_OK; }
HRESULT WINAPI SoftDirectDraw::RestoreDisplayMode() { return DD_OK; }
HRESULT WINAPI SoftDirectDraw::WaitForVerticalBlank(DWORD, HANDLE) { return DD_OK; }

/* not used by the engine */
HRESULT WINAPI SoftDirectDraw::CreatePalette(DWORD, LPPALETTEENTRY, LPDIRECTDRAWPALETTE *, IUnknown *) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw::DuplicateSurface(LPDIRECTDRAWSURFACE, LPDIRECTDRAWSURFACE *) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw::EnumSurfaces(DWORD, LPDDSURFACEDESC, LPVOID, LPDDENUMSURFACESCALLBACK) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw::GetDisplayMode(LPDDSURFACEDESC) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw::GetFourCCCodes(LPDWORD, LPDWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw::GetGDISurface(LPDIRECTDRAWSURFACE *) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw::GetMonitorFrequency(LPDWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw::GetScanLine(LPDWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw::GetVerticalBlankStatus(LPBOOL) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw::Initialize(GUID *) { return DDERR_UNSUPPORTED; }

} // namespace engine::gfxengine::opengl

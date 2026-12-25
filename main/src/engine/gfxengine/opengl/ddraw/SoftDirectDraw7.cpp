/* SoftDirectDraw7.cpp - see SoftDirectDraw7.hpp. */
#include "engine/gfxengine/opengl/ddraw/SoftDirectDraw7.hpp"
#include <stddef.h>
#include <string.h>
#include "engine/gfxengine/GfxConstants.hpp"
#include "engine/gfxengine/opengl/DirectDrawBackend.hpp"
#include "engine/gfxengine/opengl/hardware/SoftDirect3D7.hpp"
#include "engine/gfxengine/opengl/ddraw/SoftClipper.hpp"
#include "engine/gfxengine/opengl/SoftDisplay.hpp"
#include "engine/gfxengine/opengl/ddraw/SoftSurface.hpp"

namespace engine::gfxengine::opengl {

namespace {

constexpr DWORD kVideoMemory = 256u << 20; /* reported, never used up; positive as a signed number too */

} /* namespace */

SoftDirectDraw7::SoftDirectDraw7() { SoftDisplay::Instance().AddDirectDraw(); }

HRESULT WINAPI SoftDirectDraw7::QueryInterface(REFIID iid, LPVOID *out)
{
    if (DirectDrawBackend::HardwareEnabled()
        && memcmp(&iid, constants::kIidDirect3D7, sizeof constants::kIidDirect3D7) == 0) {
        *out = static_cast<IDirect3D7 *>(new SoftDirect3D7());
        return DD_OK;
    }
    if (memcmp(&iid, constants::kIidDirectDraw7, sizeof constants::kIidDirectDraw7) != 0) {
        *out = NULL;
        return E_NOINTERFACE; /* without Direct3D the engine renders in software */
    }
    AddRef();
    *out = static_cast<IDirectDraw7 *>(this);
    return DD_OK;
}

ULONG WINAPI SoftDirectDraw7::AddRef() { return ++references; }

ULONG WINAPI SoftDirectDraw7::Release()
{
    const ULONG left = --references;
    if (left == 0) {
        SoftDisplay::Instance().RemoveDirectDraw();
        delete this;
    }
    return left;
}

HRESULT WINAPI SoftDirectDraw7::CreateClipper(DWORD, LPDIRECTDRAWCLIPPER *out, IUnknown *)
{
    *out = new SoftClipper();
    return DD_OK;
}

HRESULT WINAPI SoftDirectDraw7::CreateSurface(LPDDSURFACEDESC2 desc, LPDIRECTDRAWSURFACE7 *out, IUnknown *)
{
    *out = SoftSurface::Create(*desc);
    return *out != NULL ? DD_OK : DDERR_OUTOFMEMORY;
}

HRESULT WINAPI SoftDirectDraw7::EnumDisplayModes(DWORD, LPDDSURFACEDESC2, LPVOID context,
                                                 LPDDENUMMODESCALLBACK2 callback)
{
    DEVMODEA mode = {};
    mode.dmSize = sizeof mode;
    for (DWORD i = 0; EnumDisplaySettingsA(NULL, i, &mode); ++i) {
        if (mode.dmBitsPerPel != 32)
            continue;
        DDSURFACEDESC2 desc = {};
        desc.dwSize = sizeof desc;
        desc.dwFlags = DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
        desc.dwHeight = mode.dmPelsHeight;
        desc.dwWidth = mode.dmPelsWidth;
        desc.ddpfPixelFormat.dwSize = sizeof desc.ddpfPixelFormat;
        desc.ddpfPixelFormat.dwFlags = DDPF_RGB;
        desc.ddpfPixelFormat.dwRGBBitCount = 16;
        if (callback(&desc, context) == DDENUMRET_CANCEL)
            break;
    }
    return DD_OK;
}

HRESULT WINAPI SoftDirectDraw7::GetCaps(LPDDCAPS driver, LPDDCAPS)
{
    if (driver == NULL)
        return DD_OK;
    const DWORD size = driver->dwSize;
    DDCAPS caps = {};
    caps.dwSize = size;
    caps.dwCaps = DDCAPS_BLT | DDCAPS_COLORKEY | DDCAPS_BLTCOLORFILL;
    caps.dwVidMemTotal = kVideoMemory;
    caps.dwVidMemFree = kVideoMemory;
    memcpy(driver, &caps, size < sizeof caps ? size : sizeof caps);
    return DD_OK;
}

HRESULT WINAPI SoftDirectDraw7::SetCooperativeLevel(HWND hwnd, DWORD flags)
{
    SoftDisplay::Instance().SetCooperativeLevel(hwnd, (flags & DDSCL_FULLSCREEN) != 0);
    return DD_OK;
}

HRESULT WINAPI SoftDirectDraw7::SetDisplayMode(DWORD width, DWORD height, DWORD, DWORD, DWORD)
{
    return SoftDisplay::Instance().SetDisplayMode(width, height) ? DD_OK : DDERR_UNSUPPORTED;
}

HRESULT WINAPI SoftDirectDraw7::GetDeviceIdentifier(LPDDDEVICEIDENTIFIER2 identifier, DWORD)
{
    /* up to dwWHQLLevel: the engine's buffer ends there (0x42C bytes, without the structure's tail padding) */
    memset(identifier, 0, offsetof(DDDEVICEIDENTIFIER2, dwWHQLLevel) + sizeof identifier->dwWHQLLevel);
    strcpy(identifier->szDriver, "S4Rebuild");
    strcpy(identifier->szDescription, "software DirectDraw on OpenGL");
    return DD_OK;
}

HRESULT WINAPI SoftDirectDraw7::GetAvailableVidMem(LPDDSCAPS2, LPDWORD total, LPDWORD free)
{
    if (total != NULL)
        *total = kVideoMemory;
    /* asked for the object cache surfaces only: too little for any, as on a card above 2 GB with Windows' Direct3D
     * (its sizes are negative to the engine's signed test) */
    if (free != NULL)
        *free = 1u << 20;
    return DD_OK;
}

HRESULT WINAPI SoftDirectDraw7::Compact() { return DD_OK; }
HRESULT WINAPI SoftDirectDraw7::FlipToGDISurface() { return DD_OK; }
HRESULT WINAPI SoftDirectDraw7::RestoreDisplayMode() { return DD_OK; }
HRESULT WINAPI SoftDirectDraw7::WaitForVerticalBlank(DWORD, HANDLE) { return DD_OK; }
HRESULT WINAPI SoftDirectDraw7::RestoreAllSurfaces() { return DD_OK; }
HRESULT WINAPI SoftDirectDraw7::TestCooperativeLevel() { return DD_OK; }

/* not used by the engine */
HRESULT WINAPI SoftDirectDraw7::CreatePalette(DWORD, LPPALETTEENTRY, LPDIRECTDRAWPALETTE *, IUnknown *) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw7::DuplicateSurface(LPDIRECTDRAWSURFACE7, LPDIRECTDRAWSURFACE7 *) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw7::EnumSurfaces(DWORD, LPDDSURFACEDESC2, LPVOID, LPDDENUMSURFACESCALLBACK7) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw7::GetDisplayMode(LPDDSURFACEDESC2) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw7::GetFourCCCodes(LPDWORD, LPDWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw7::GetGDISurface(LPDIRECTDRAWSURFACE7 *) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw7::GetMonitorFrequency(LPDWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw7::GetScanLine(LPDWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw7::GetVerticalBlankStatus(LPBOOL) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw7::Initialize(GUID *) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw7::GetSurfaceFromDC(HDC, LPDIRECTDRAWSURFACE7 *) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw7::StartModeTest(LPSIZE, DWORD, DWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftDirectDraw7::EvaluateMode(DWORD, DWORD *) { return DDERR_UNSUPPORTED; }

} // namespace engine::gfxengine::opengl

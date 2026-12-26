/*
 * SoftSurface.hpp - SoftSurface: a DirectDraw surface in memory (16 bit), with the IDirectDrawSurface7 vtable. The
 * IDirectDrawSurface calls of the older interface are a prefix of it, so one class serves both. The pixels are a DIB
 * section, so GetDC gives GDI the same memory. No original counterpart.
 */
#ifndef S4R_ENGINE_GFXENGINE_OPENGL_DDRAW_SOFTSURFACE_HPP
#define S4R_ENGINE_GFXENGINE_OPENGL_DDRAW_SOFTSURFACE_HPP

#include <windows.h>
#include <ddraw.h>
#include <stdint.h>
#include "engine/gfxengine/opengl/hardware/GpuImage.hpp"

namespace engine::gfxengine::opengl {

class SoftClipper;

class SoftSurface final : public IDirectDrawSurface7 {
public:
    /* from the description given to CreateSurface; NULL when the memory cannot be had */
    static SoftSurface *Create(const DDSURFACEDESC2 &desc);

    uint32_t Width() const { return width; }
    uint32_t Height() const { return height; }
    uint32_t Pitch() const { return pitch; }
    /* the pixels for the CPU: read back first when a device has drawn to the surface */
    const uint8_t *Bits()
    {
        image.BeforeCpuAccess(Pixels());
        return bits;
    }
    /* for a device: binds the current pixels as a texture, or as what is drawn to */
    void BindAsTexture() { image.Texture(Pixels()); }
    /* the size and pixel format */
    SurfacePixels Format() const { return Pixels(); }
    bool BindAsTarget() { return image.BindTarget(Pixels()); }
    void Drawn();
    bool OnGpu() const { return image.OnGpu(); }
    bool Is555() const { return format.dwGBitMask == 0x3E0; }

    HRESULT WINAPI QueryInterface(REFIID, LPVOID *) override;
    ULONG WINAPI AddRef() override;
    ULONG WINAPI Release() override;
    HRESULT WINAPI AddAttachedSurface(LPDIRECTDRAWSURFACE7) override;
    HRESULT WINAPI AddOverlayDirtyRect(LPRECT) override;
    HRESULT WINAPI Blt(LPRECT, LPDIRECTDRAWSURFACE7, LPRECT, DWORD, LPDDBLTFX) override;
    HRESULT WINAPI BltBatch(LPDDBLTBATCH, DWORD, DWORD) override;
    HRESULT WINAPI BltFast(DWORD, DWORD, LPDIRECTDRAWSURFACE7, LPRECT, DWORD) override;
    HRESULT WINAPI DeleteAttachedSurface(DWORD, LPDIRECTDRAWSURFACE7) override;
    HRESULT WINAPI EnumAttachedSurfaces(LPVOID, LPDDENUMSURFACESCALLBACK7) override;
    HRESULT WINAPI EnumOverlayZOrders(DWORD, LPVOID, LPDDENUMSURFACESCALLBACK7) override;
    HRESULT WINAPI Flip(LPDIRECTDRAWSURFACE7, DWORD) override;
    HRESULT WINAPI GetAttachedSurface(LPDDSCAPS2, LPDIRECTDRAWSURFACE7 *) override;
    HRESULT WINAPI GetBltStatus(DWORD) override;
    HRESULT WINAPI GetCaps(LPDDSCAPS2) override;
    HRESULT WINAPI GetClipper(LPDIRECTDRAWCLIPPER *) override;
    HRESULT WINAPI GetColorKey(DWORD, LPDDCOLORKEY) override;
    HRESULT WINAPI GetDC(HDC *) override;
    HRESULT WINAPI GetFlipStatus(DWORD) override;
    HRESULT WINAPI GetOverlayPosition(LPLONG, LPLONG) override;
    HRESULT WINAPI GetPalette(LPDIRECTDRAWPALETTE *) override;
    HRESULT WINAPI GetPixelFormat(LPDDPIXELFORMAT) override;
    HRESULT WINAPI GetSurfaceDesc(LPDDSURFACEDESC2) override;
    HRESULT WINAPI Initialize(LPDIRECTDRAW, LPDDSURFACEDESC2) override;
    HRESULT WINAPI IsLost() override;
    HRESULT WINAPI Lock(LPRECT, LPDDSURFACEDESC2, DWORD, HANDLE) override;
    HRESULT WINAPI ReleaseDC(HDC) override;
    HRESULT WINAPI Restore() override;
    HRESULT WINAPI SetClipper(LPDIRECTDRAWCLIPPER) override;
    HRESULT WINAPI SetColorKey(DWORD, LPDDCOLORKEY) override;
    HRESULT WINAPI SetOverlayPosition(LONG, LONG) override;
    HRESULT WINAPI SetPalette(LPDIRECTDRAWPALETTE) override;
    HRESULT WINAPI Unlock(LPRECT) override;
    HRESULT WINAPI UpdateOverlay(LPRECT, LPDIRECTDRAWSURFACE7, LPRECT, DWORD, LPDDOVERLAYFX) override;
    HRESULT WINAPI UpdateOverlayDisplay(DWORD) override;
    HRESULT WINAPI UpdateOverlayZOrder(DWORD, LPDIRECTDRAWSURFACE7) override;
    HRESULT WINAPI GetDDInterface(LPVOID *) override;
    HRESULT WINAPI PageLock(DWORD) override;
    HRESULT WINAPI PageUnlock(DWORD) override;
    HRESULT WINAPI SetSurfaceDesc(LPDDSURFACEDESC2, DWORD) override;
    HRESULT WINAPI SetPrivateData(REFGUID, LPVOID, DWORD, DWORD) override;
    HRESULT WINAPI GetPrivateData(REFGUID, LPVOID, LPDWORD) override;
    HRESULT WINAPI FreePrivateData(REFGUID) override;
    HRESULT WINAPI GetUniquenessValue(LPDWORD) override;
    HRESULT WINAPI ChangeUniquenessValue() override;
    HRESULT WINAPI SetPriority(DWORD) override;
    HRESULT WINAPI GetPriority(LPDWORD) override;
    HRESULT WINAPI SetLOD(DWORD) override;
    HRESULT WINAPI GetLOD(LPDWORD) override;

private:
    SoftSurface() {}
    bool Allocate(uint32_t w, uint32_t h, const DDPIXELFORMAT &pixels);
    uint16_t *Row(int32_t y) { return reinterpret_cast<uint16_t *>(bits + y * static_cast<int32_t>(pitch)); }
    bool Contains(const RECT &rect) const;
    void Describe(DDSURFACEDESC2 &desc) const;
    HRESULT Copy(RECT dest, SoftSurface &source, RECT from, bool keyed);
    void Fill(const RECT &rect, uint16_t colour);
    void Written();
    SurfacePixels Pixels() const { return {bits, width, height, pitch, format.dwGBitMask, format.dwRGBAlphaBitMask}; }

    ULONG references = 1;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t pitch = 0;
    DWORD caps = 0;
    DDPIXELFORMAT format = {};
    HBITMAP bitmap = NULL;
    uint8_t *bits = NULL; /* row 0; kGuardRows spare rows lie before and after the surface */
    HDC memoryDc = NULL;
    HGDIOBJ previousBitmap = NULL;
    bool hasSourceKey = false;
    uint16_t sourceKey = 0;
    SoftClipper *clipper = NULL;
    SoftSurface *backBuffer = NULL;
    GpuImage image;
};

} // namespace engine::gfxengine::opengl

#endif

/* SoftSurface.cpp - see SoftSurface.hpp. */
#include "engine/gfxengine/opengl/ddraw/SoftSurface.hpp"
#include <string.h>
#include "engine/gfxengine/opengl/ddraw/SoftClipper.hpp"
#include "engine/gfxengine/opengl/SoftDisplay.hpp"

namespace engine::gfxengine::opengl {

namespace {

/* spare rows around the pixels: the engine's software loops were written for video memory with slack */
constexpr uint32_t kGuardRows = 16;

DDPIXELFORMAT Rgb565()
{
    DDPIXELFORMAT pixels = {};
    pixels.dwSize = sizeof pixels;
    pixels.dwFlags = DDPF_RGB;
    pixels.dwRGBBitCount = 16;
    pixels.dwRBitMask = 0xF800;
    pixels.dwGBitMask = 0x7E0;
    pixels.dwBBitMask = 0x1F;
    return pixels;
}

RECT Bounds(uint32_t width, uint32_t height)
{
    return RECT{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
}

} /* namespace */

SoftSurface *SoftSurface::Create(const DDSURFACEDESC2 &desc)
{
    SoftSurface *surface = new SoftSurface();
    surface->caps = desc.ddsCaps.dwCaps;
    const bool primary = (surface->caps & DDSCAPS_PRIMARYSURFACE) != 0;
    uint32_t w = desc.dwWidth, h = desc.dwHeight;
    if (primary) {
        w = SoftDisplay::Instance().Width();
        h = SoftDisplay::Instance().Height();
    }
    const DDPIXELFORMAT pixels = (desc.dwFlags & DDSD_PIXELFORMAT) ? desc.ddpfPixelFormat : Rgb565();
    if (!surface->Allocate(w, h, pixels)) {
        delete surface;
        return NULL;
    }
    if ((desc.dwFlags & DDSD_BACKBUFFERCOUNT) && desc.dwBackBufferCount != 0) {
        SoftSurface *back = new SoftSurface();
        back->caps = DDSCAPS_BACKBUFFER;
        if (!back->Allocate(w, h, pixels)) {
            delete back;
            surface->Release();
            return NULL;
        }
        surface->backBuffer = back;
    }
    if (primary)
        SoftDisplay::Instance().SetPrimary(surface);
    return surface;
}

bool SoftSurface::Allocate(uint32_t w, uint32_t h, const DDPIXELFORMAT &pixels)
{
    if (w == 0 || h == 0 || w > 0x2000 || h > 0x2000)
        return false;
    width = w;
    height = h;
    pitch = (w * 2 + 3) & ~3u;
    format = pixels;
    format.dwSize = sizeof format;
    if (!(format.dwFlags & DDPF_ALPHAPIXELS))
        format.dwRGBAlphaBitMask = 0;

    struct {
        BITMAPINFOHEADER header;
        DWORD masks[3];
    } info = {};
    info.header.biSize = sizeof info.header;
    info.header.biWidth = static_cast<LONG>(w);
    info.header.biHeight = -static_cast<LONG>(h + 2 * kGuardRows); /* top-down */
    info.header.biPlanes = 1;
    info.header.biBitCount = 16;
    info.header.biCompression = BI_BITFIELDS;
    info.masks[0] = pixels.dwRBitMask;
    info.masks[1] = pixels.dwGBitMask;
    info.masks[2] = pixels.dwBBitMask;
    void *memory = NULL;
    bitmap = CreateDIBSection(NULL, reinterpret_cast<BITMAPINFO *>(&info), DIB_RGB_COLORS, &memory, NULL, 0);
    if (bitmap == NULL)
        return false;
    bits = static_cast<uint8_t *>(memory) + kGuardRows * pitch;
    return true;
}

bool SoftSurface::Contains(const RECT &rect) const
{
    return rect.left >= 0 && rect.top >= 0 && rect.right <= static_cast<LONG>(width)
           && rect.bottom <= static_cast<LONG>(height) && rect.left < rect.right && rect.top < rect.bottom;
}

void SoftSurface::Drawn()
{
    image.Drawn();
    SoftDisplay::Instance().Written(this);
}

/* shows the surface when it is the primary one; who wrote it has told `image` */
void SoftSurface::Written()
{
    SoftDisplay::Instance().Written(this);
}

/* For the editor, whose minimap is a window of its own, which gets the screen's blits through a second clipper (the game
 * has one window). `written` is the blit's rectangle. The presenter draws the engine's window only, so the other window's part of the screen is copied with
 * GDI. */
void SoftSurface::ShowInClipperWindow(const RECT &written)
{
    HWND target = NULL;
    if (clipper == NULL || clipper->GetHWnd(&target) != DD_OK || target == NULL
        || target == SoftDisplay::Instance().Window() || !SoftDisplay::Instance().IsPrimary(this))
        return;
    RECT client;
    POINT origin = {0, 0};
    if (!GetClientRect(target, &client) || !ClientToScreen(target, &origin))
        return;
    const RECT shown = {origin.x, origin.y, origin.x + client.right, origin.y + client.bottom};
    const RECT bounds = Bounds(width, height);
    RECT part;
    if (!IntersectRect(&part, &shown, &bounds) || !IntersectRect(&part, &part, &written))
        return;

    struct {
        BITMAPINFOHEADER header;
        DWORD masks[3];
    } info = {};
    info.header.biSize = sizeof info.header;
    info.header.biWidth = static_cast<LONG>(pitch / 2);
    info.header.biHeight = -(part.bottom - part.top); /* top down, from the first row shown */
    info.header.biPlanes = 1;
    info.header.biBitCount = 16;
    info.header.biCompression = BI_BITFIELDS;
    info.masks[0] = format.dwRBitMask;
    info.masks[1] = format.dwGBitMask;
    info.masks[2] = format.dwBBitMask;
    const uint8_t *rows = Bits() + static_cast<size_t>(part.top) * pitch;
    const HDC context = ::GetDC(target); /* not the surface's own GetDC */
    StretchDIBits(context, part.left - origin.x, part.top - origin.y, part.right - part.left, part.bottom - part.top,
                  part.left, 0, part.right - part.left, part.bottom - part.top, rows,
                  reinterpret_cast<const BITMAPINFO *>(&info), DIB_RGB_COLORS, SRCCOPY);
    ::ReleaseDC(target, context);
}

void SoftSurface::Fill(const RECT &rect, uint16_t colour)
{
    if (image.OnGpu() && image.Fill(Pixels(), rect, colour))
        return;
    image.BeforeCpuAccess(Pixels(), rect.left == 0 && rect.top == 0 && rect.right == static_cast<LONG>(width)
                                        && rect.bottom == static_cast<LONG>(height));
    image.CpuWritten();
    for (LONG y = rect.top; y < rect.bottom; ++y) {
        uint16_t *row = Row(y);
        for (LONG x = rect.left; x < rect.right; ++x)
            row[x] = colour;
    }
}

/* dest and from are non-empty; dest may reach outside the surface only when a clipper is attached */
HRESULT SoftSurface::Copy(RECT dest, SoftSurface &source, RECT from, bool keyed)
{
    if (!source.Contains(from))
        return DDERR_INVALIDRECT;
    const LONG destWidth = dest.right - dest.left, destHeight = dest.bottom - dest.top;
    const LONG fromWidth = from.right - from.left, fromHeight = from.bottom - from.top;
    if (destWidth <= 0 || destHeight <= 0 || (clipper == NULL && !Contains(dest)))
        return DDERR_INVALIDRECT;
    const RECT bounds = Bounds(width, height);
    RECT clipped;
    if (!IntersectRect(&clipped, &dest, &bounds))
        return DD_OK;

    const bool stretched = destWidth != fromWidth || destHeight != fromHeight;
    const bool plain = !(keyed && source.hasSourceKey) && &source != this;
    const bool whole = EqualRect(&clipped, &bounds) && plain;
    /* a plain copy of what a device drew stays on the GPU (a stretched one only unclipped, to keep its scale) */
    if (plain && source.image.OnGpu() && (!stretched || EqualRect(&clipped, &dest))) {
        RECT part = from;
        if (!stretched) {
            part = clipped;
            OffsetRect(&part, from.left - dest.left, from.top - dest.top);
        }
        if (image.Blit(Pixels(), clipped, source.image, source.Pixels(), part, whole))
            return DD_OK;
    }
    /* a surface copied onto itself is the scroll of the view: it stays on the GPU too */
    if (&source == this && !stretched && !(keyed && hasSourceKey) && image.OnGpu()) {
        RECT part = clipped;
        OffsetRect(&part, from.left - dest.left, from.top - dest.top);
        if (image.Move(Pixels(), clipped, part))
            return DD_OK;
    }
    source.image.BeforeCpuAccess(source.Pixels());
    /* onto a picture that is on the GPU, CPU pixels are drawn there, not copied after a read back */
    if (&source != this && image.OnGpu()
        && image.Draw(Pixels(), dest, clipped, source.Row(0), source.pitch, from, keyed && source.hasSourceKey,
                      source.sourceKey))
        return DD_OK;
    image.BeforeCpuAccess(Pixels(), whole);
    image.CpuWritten();
    /* rows are taken bottom-up when a surface is copied downwards onto itself */
    const bool upwards = &source == this && dest.top > from.top;
    for (LONG n = 0; n < clipped.bottom - clipped.top; ++n) {
        const LONG y = upwards ? clipped.bottom - 1 - n : clipped.top + n;
        const LONG fromY = from.top + (stretched ? (y - dest.top) * fromHeight / destHeight : y - dest.top);
        uint16_t *out = Row(y);
        const uint16_t *in = source.Row(fromY);
        if (!stretched && !(keyed && source.hasSourceKey)) {
            memmove(out + clipped.left, in + from.left + (clipped.left - dest.left),
                    (clipped.right - clipped.left) * sizeof(uint16_t));
            continue;
        }
        for (LONG x = clipped.left; x < clipped.right; ++x) {
            const LONG fromX = from.left + (stretched ? (x - dest.left) * fromWidth / destWidth : x - dest.left);
            const uint16_t pixel = in[fromX];
            if (!(keyed && source.hasSourceKey && pixel == source.sourceKey))
                out[x] = pixel;
        }
    }
    return DD_OK;
}

HRESULT WINAPI SoftSurface::Blt(LPRECT destRect, LPDIRECTDRAWSURFACE7 sourceSurface, LPRECT sourceRect, DWORD flags,
                                LPDDBLTFX fx)
{
    const RECT dest = destRect ? *destRect : Bounds(width, height);
    if (flags & DDBLT_COLORFILL) {
        if (fx == NULL)
            return DDERR_INVALIDPARAMS;
        const RECT bounds = Bounds(width, height);
        RECT clipped;
        if (IntersectRect(&clipped, &dest, &bounds))
            Fill(clipped, static_cast<uint16_t>(fx->dwFillColor));
        Written();
        return DD_OK;
    }
    if (sourceSurface == NULL)
        return DD_OK; /* depth fills: there is no depth buffer */
    SoftSurface &source = *static_cast<SoftSurface *>(sourceSurface);
    const HRESULT result = Copy(dest, source, sourceRect ? *sourceRect : Bounds(source.width, source.height),
                                (flags & DDBLT_KEYSRC) != 0);
    if (result == DD_OK) {
        Written();
        ShowInClipperWindow(dest);
    }
    return result;
}

HRESULT WINAPI SoftSurface::BltFast(DWORD x, DWORD y, LPDIRECTDRAWSURFACE7 sourceSurface, LPRECT sourceRect,
                                    DWORD flags)
{
    if (sourceSurface == NULL)
        return DDERR_INVALIDPARAMS;
    SoftSurface &source = *static_cast<SoftSurface *>(sourceSurface);
    const RECT from = sourceRect ? *sourceRect : Bounds(source.width, source.height);
    const RECT dest = {static_cast<LONG>(x), static_cast<LONG>(y), static_cast<LONG>(x) + from.right - from.left,
                       static_cast<LONG>(y) + from.bottom - from.top};
    const HRESULT result = Copy(dest, source, from, (flags & DDBLTFAST_SRCCOLORKEY) != 0);
    if (result == DD_OK) {
        Written();
        ShowInClipperWindow(dest);
    }
    return result;
}

HRESULT WINAPI SoftSurface::Flip(LPDIRECTDRAWSURFACE7, DWORD)
{
    if (backBuffer == NULL)
        return DDERR_NOTFLIPPABLE;
    /* a copy, so the back buffer keeps the frame */
    const RECT all = Bounds(width, height);
    if (!backBuffer->image.OnGpu() || !image.Blit(Pixels(), all, backBuffer->image, backBuffer->Pixels(), all, true)) {
        backBuffer->image.BeforeCpuAccess(backBuffer->Pixels());
        image.BeforeCpuAccess(Pixels(), true);
        memcpy(bits, backBuffer->bits, pitch * height);
        image.CpuWritten();
    }
    Written();
    return DD_OK;
}

void SoftSurface::Describe(DDSURFACEDESC2 &desc) const
{
    /* only fields that DDSURFACEDESC has too: the caller may pass the shorter one */
    desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PITCH | DDSD_PIXELFORMAT;
    desc.dwHeight = height;
    desc.dwWidth = width;
    desc.lPitch = static_cast<LONG>(pitch);
    desc.ddpfPixelFormat = format;
    desc.ddsCaps.dwCaps = caps;
}

HRESULT WINAPI SoftSurface::GetSurfaceDesc(LPDDSURFACEDESC2 desc)
{
    Describe(*desc);
    return DD_OK;
}

HRESULT WINAPI SoftSurface::Lock(LPRECT rect, LPDDSURFACEDESC2 desc, DWORD, HANDLE)
{
    GdiFlush();
    image.BeforeCpuAccess(Pixels());
    Describe(*desc);
    desc->lpSurface = rect ? static_cast<void *>(Row(rect->top) + rect->left) : static_cast<void *>(bits);
    return DD_OK;
}

HRESULT WINAPI SoftSurface::Unlock(LPRECT)
{
    image.CpuWritten();
    Written();
    return DD_OK;
}

HRESULT WINAPI SoftSurface::GetDC(HDC *dc)
{
    if (memoryDc == NULL) {
        memoryDc = CreateCompatibleDC(NULL);
        if (memoryDc == NULL)
            return DDERR_GENERIC;
        previousBitmap = SelectObject(memoryDc, bitmap);
    }
    image.BeforeCpuAccess(Pixels());
    SetViewportOrgEx(memoryDc, 0, kGuardRows, NULL);
    *dc = memoryDc;
    return DD_OK;
}

HRESULT WINAPI SoftSurface::ReleaseDC(HDC)
{
    GdiFlush();
    image.CpuWritten();
    Written();
    return DD_OK;
}

HRESULT WINAPI SoftSurface::GetPixelFormat(LPDDPIXELFORMAT pixels)
{
    *pixels = format;
    return DD_OK;
}

HRESULT WINAPI SoftSurface::GetAttachedSurface(LPDDSCAPS2, LPDIRECTDRAWSURFACE7 *out)
{
    if (backBuffer == NULL)
        return DDERR_NOTFOUND;
    backBuffer->AddRef();
    *out = backBuffer;
    return DD_OK;
}

HRESULT WINAPI SoftSurface::SetColorKey(DWORD flags, LPDDCOLORKEY key)
{
    if (flags & DDCKEY_SRCBLT) {
        hasSourceKey = key != NULL;
        sourceKey = key ? static_cast<uint16_t>(key->dwColorSpaceLowValue) : 0;
    }
    return DD_OK;
}

HRESULT WINAPI SoftSurface::SetClipper(LPDIRECTDRAWCLIPPER next)
{
    if (next != NULL)
        next->AddRef();
    if (clipper != NULL)
        clipper->Release();
    clipper = static_cast<SoftClipper *>(next);
    return DD_OK;
}

HRESULT WINAPI SoftSurface::QueryInterface(REFIID, LPVOID *out)
{
    *out = NULL;
    return E_NOINTERFACE;
}

ULONG WINAPI SoftSurface::AddRef() { return ++references; }

ULONG WINAPI SoftSurface::Release()
{
    const ULONG left = --references;
    if (left == 0) {
        SoftDisplay::Instance().Forget(this);
        SetClipper(NULL);
        image.Free();
        if (backBuffer != NULL)
            backBuffer->Release();
        if (memoryDc != NULL) {
            SelectObject(memoryDc, previousBitmap);
            DeleteDC(memoryDc);
        }
        if (bitmap != NULL)
            DeleteObject(bitmap);
        delete this;
    }
    return left;
}

HRESULT WINAPI SoftSurface::IsLost() { return DD_OK; }
HRESULT WINAPI SoftSurface::Restore() { return DD_OK; }
HRESULT WINAPI SoftSurface::GetBltStatus(DWORD) { return DD_OK; }
HRESULT WINAPI SoftSurface::GetFlipStatus(DWORD) { return DD_OK; }
HRESULT WINAPI SoftSurface::PageLock(DWORD) { return DD_OK; }
HRESULT WINAPI SoftSurface::PageUnlock(DWORD) { return DD_OK; }
HRESULT WINAPI SoftSurface::SetPriority(DWORD) { return DD_OK; }
HRESULT WINAPI SoftSurface::SetLOD(DWORD) { return DD_OK; }

HRESULT WINAPI SoftSurface::GetCaps(LPDDSCAPS2 out)
{
    out->dwCaps = caps;
    return DD_OK;
}

/* not used by the engine */
HRESULT WINAPI SoftSurface::AddAttachedSurface(LPDIRECTDRAWSURFACE7) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::AddOverlayDirtyRect(LPRECT) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::BltBatch(LPDDBLTBATCH, DWORD, DWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::DeleteAttachedSurface(DWORD, LPDIRECTDRAWSURFACE7) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::EnumAttachedSurfaces(LPVOID, LPDDENUMSURFACESCALLBACK7) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::EnumOverlayZOrders(DWORD, LPVOID, LPDDENUMSURFACESCALLBACK7) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::GetClipper(LPDIRECTDRAWCLIPPER *) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::GetColorKey(DWORD, LPDDCOLORKEY) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::GetOverlayPosition(LPLONG, LPLONG) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::GetPalette(LPDIRECTDRAWPALETTE *) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::Initialize(LPDIRECTDRAW, LPDDSURFACEDESC2) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::SetOverlayPosition(LONG, LONG) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::SetPalette(LPDIRECTDRAWPALETTE) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::UpdateOverlay(LPRECT, LPDIRECTDRAWSURFACE7, LPRECT, DWORD, LPDDOVERLAYFX) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::UpdateOverlayDisplay(DWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::UpdateOverlayZOrder(DWORD, LPDIRECTDRAWSURFACE7) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::GetDDInterface(LPVOID *) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::SetSurfaceDesc(LPDDSURFACEDESC2, DWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::SetPrivateData(REFGUID, LPVOID, DWORD, DWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::GetPrivateData(REFGUID, LPVOID, LPDWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::FreePrivateData(REFGUID) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::GetUniquenessValue(LPDWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::ChangeUniquenessValue() { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::GetPriority(LPDWORD) { return DDERR_UNSUPPORTED; }
HRESULT WINAPI SoftSurface::GetLOD(LPDWORD) { return DDERR_UNSUPPORTED; }

} // namespace engine::gfxengine::opengl

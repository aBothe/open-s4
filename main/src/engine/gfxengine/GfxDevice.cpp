/*
 * GfxDevice.cpp - 0x18C01950 (rebuilt): the software DirectDraw creator of GfxEngine.dll, a thiscall with two stack
 * arguments (ret 8): fullscreen (byte) and the window handle. Ported from docs\InitEngine-chain.asm.txt; the error
 * codes and the trace texts are the original's.
 */
#include "s4.h"
#include "engine/gfxengine/GfxDevice.hpp"

namespace engine::gfxengine {

namespace {
/* IDirectDraw (stdcall, COM): slots 20 and 21 (0x50, 0x54) and GetCaps (slot 11, 0x2C) */
typedef uint32_t(CC_STDCALL *DDSetCoopFn)(void *self, void *hwnd, uint32_t flags);
typedef uint32_t(CC_STDCALL *DDSetModeFn)(void *self, uint32_t w, uint32_t h, uint32_t bpp);
typedef uint32_t(CC_STDCALL *DDGetCapsFn)(void *self, void *caps, void *helCaps);
typedef uint32_t(CC_STDCALL *DDReleaseFn)(void *self);
/* the surface wrapper (NewSurface): vtable slots by byte offset, all thiscall */
typedef uint32_t(CC_THISCALL *WrapCreateFn)(void *self, void *target, uint32_t a, uint32_t b, uint32_t c, uint32_t d,
                                            uint32_t e, uint32_t f, uint32_t g, uint32_t h, uint32_t i);
typedef uint32_t(CC_THISCALL *WrapPixelFormatFn)(void *self, uint32_t *pf);
typedef uint32_t(CC_THISCALL *WrapBitDepthFn)(void *self, uint32_t *bpp);
typedef uint32_t(CC_THISCALL *WrapSizeFn)(void *self, uint32_t *w, uint32_t *h);
typedef void(CC_THISCALL *WrapVoidFn)(void *self);

inline void **VTable(void *obj) { return *(void ***)obj; }
template <class T>
inline void Release(T *&p)
{
    if (p) {
        ((DDReleaseFn)VTable(p)[2])(p); /* IUnknown::Release */
        p = NULL;
    }
}
} /* namespace */

/* 0x18C01950: the software DirectDraw creator. The object is the device (this = 0x18C664F4 object). */
uint32_t GfxDevice::CreateSoftware(bool fullscreen, void *hwnd)
{
    GAME_VAR(uint8_t, 0x18C3B378) = 0; /* a flag of the original, cleared on entry */
    if (DirectDrawGlobal() != NULL) {
        GFX_TRACE("GFX ENGINE: DirectDraw already loaded");
        return 3;
    }

    uint32_t hr = DirectDrawCreate(reinterpret_cast<void **>(&this->dd));
    if (hr != 0) {
        ReportError(hr, "CreateDirectDrawObject");
        return 3;
    }
    DirectDrawGlobal() = this->dd;

    /* SetCooperativeLevel: exclusive fullscreen (0x11) or normal (8); the window only when fullscreen */
    uint32_t flags = fullscreen ? 0x11 : 0x08;
    hr = ((DDSetCoopFn)VTable(this->dd)[0x50 / 4])(this->dd, fullscreen ? hwnd : NULL, flags);
    if (hr != 0) {
        DeviceCleanup(this);
        ReportError(hr, "SetCooperativeLevel");
        return 5;
    }

    /* SetDisplayMode for the fullscreen case (the requested resolution of the render configuration) */
    if (fullscreen) {
        uint32_t width = RenderConfig().width;
        uint32_t height = RenderConfig().height;
        hr = ((DDSetModeFn)VTable(this->dd)[0x54 / 4])(this->dd, width, height, 0x10);
        if (hr != 0) {
            ReportError(hr, "SetDisplayMode");
            GFX_TRACE("GFX ENGINE: Couldn't set the requested resolution of %d x %d.", width, height);
            return 0x18;
        }
    }

    /* the primary surface wrapper, and its CreatePrimarySurface (slot 0x2C of the wrapper, thiscall) */
    this->primarySurface = NewSurface(true);
    if (this->primarySurface == NULL) {
        DeviceCleanup(this);
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return 0x0A;
    }
    /* the primary surface: (dd, 0, 0, 1, 0, 0, 0, 1, 0, fullscreen of the configuration) */
    hr = ((WrapCreateFn)VTable(this->primarySurface)[0x2C / 4])(this->primarySurface, this->dd, 0, 0, 1, 0, 0, 0, 1, 0,
                                                       RenderConfig().fullscreen);
    if (hr != 0) {
        DeviceCleanup(this);
        ReportError(hr, "CreatePrimarySurface");
        return 8;
    }

    /* the pixel format of the primary surface */
    uint32_t pf = 0;
    hr = ((WrapPixelFormatFn)VTable(this->primarySurface)[0x34 / 4])(this->primarySurface, &pf);
    if (hr != 0) {
        DeviceCleanup(this);
        ReportError(hr, "RetrievePixelFormatFromPrimarySurface");
        return 9;
    }

    /* the test surface (32 x 32 of the primary's format) */
    this->testSurface = NewSurface(true);
    if (this->testSurface == NULL) {
        DeviceCleanup(this);
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return 0x0A;
    }
    hr = ((WrapCreateFn)VTable(this->testSurface)[0x2C / 4])(this->testSurface, this->dd, 0x20, 0x20, 1, 1, 0, pf & 0xFF, 0, 0,
                                                       RenderConfig().fullscreen);
    if (hr != 0) {
        DeviceCleanup(this);
        ReportError(hr, "CreateTestSurface");
        return 7;
    }

    /* the bit depth and the size of the primary surface */
    uint32_t bpp = 0x10;
    hr = ((WrapBitDepthFn)VTable(this->primarySurface)[0x38 / 4])(this->primarySurface, &bpp);
    if (hr != 0) {
        DeviceCleanup(this);
        ReportError(hr, "GetBitDepthWhileCapChecking");
        return 0x0C;
    }
    uint32_t w = 0, h = 0;
    hr = ((WrapSizeFn)VTable(this->primarySurface)[0x3C / 4])(this->primarySurface, &w, &h);
    if (hr != 0) {
        DeviceCleanup(this);
        ReportError(hr, "GetSurfaceSizeWhileCapChecking");
        return 0x0C;
    }

    /* the video memory needed (bytes per pixel times the size) against the total video memory: DDCAPS (0x17C bytes) */
    int32_t bytesPerPixel = (int32_t)bpp + (((int32_t)bpp < 0) ? 7 : 0);
    bytesPerPixel >>= 3;
    int32_t needed = bytesPerPixel * (int32_t)w * (int32_t)h;

    uint8_t caps[0x17C] = {};
    *(uint32_t *)caps = 0x17C; /* dwSize of DDCAPS */
    hr = ((DDGetCapsFn)VTable(this->dd)[0x2C / 4])(this->dd, caps, NULL);
    if (hr != 0) {
        DeviceCleanup(this);
        ReportError(hr, "GetCapabilities");
        return 0x0B;
    }
    uint32_t dwCaps = *(uint32_t *)(caps + 0x04);
    uint32_t dwVidMemTotal = *(uint32_t *)(caps + 0x3C);
    uint32_t dwCapsB = *(uint32_t *)(caps + 0x13C); /* the second caps word of the original's check (0x15C - 0x20) */

    if ((uint32_t)(dwVidMemTotal + needed) < 0x3D0900u) {
        DeviceCleanup(this);
        GFX_TRACE("GFX ENGINE: Not enough video memory available!");
        return 0x0D;
    }

    /* the blit capabilities: colour keying (0x40) with 0x4000000, or the second word with the same bits */
    bool blitOk = (dwCaps & 0x40) && (dwCaps & 0x4000000);
    if (!blitOk)
        blitOk = (dwCapsB & 0x40) && (dwCapsB & 0x4000000);
    if (!blitOk) {
        DeviceCleanup(this);
        GFX_TRACE("GFX ENGINE: Needed blit capabilities are not supported!");
        return 0x0E;
    }
    if ((dwCaps & 0x400000) == 0) {
        DeviceCleanup(this);
        GFX_TRACE("GFX ENGINE: Color keying is not in all needed blit modes available!");
        return 0x0F;
    }

    /* success: release the temporary surfaces and the test surface */
    Release(this->surface14);
    if (this->primarySurface) {
        ((WrapVoidFn)VTable(this->primarySurface)[0])(this->primarySurface);
        GfxDelete(this->primarySurface);
        this->primarySurface = NULL;
    }
    if (this->testSurface) {
        ((WrapVoidFn)VTable(this->testSurface)[0])(this->testSurface);
        GfxDelete(this->testSurface);
        this->testSurface = NULL;
    }
    Release(this->surface10);
    Release(this->surface34);
    return 0;
}

/* the thiscall entry the hook installs at 0x18C01950 (ret 8) */
uint32_t CC_THISCALL S4R_GfxDevice_CreateSoftware(GfxDevice *self, bool fullscreen, void *hwnd)
{
    return self->CreateSoftware(fullscreen, hwnd);
}
} /* namespace engine::gfxengine */

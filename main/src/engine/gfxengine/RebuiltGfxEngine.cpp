/*
 * RebuiltGfxEngine.cpp - the methods of RebuiltGfxEngine (see RebuiltGfxEngine.hpp), rebuilt from
 * docs\InitEngine-chain.asm.txt:
 *   RebuiltGfxEngine()          0x18C04F80  thiscall, ret 0 (constructor)
 *   InitEngine                  0x18C05220  stdcall, ret 0x3C
 *   IsSoftwareRenderingAvailable 0x18C078B0 thiscall, ret 0
 *   InitRenderObject            0x18C0F5F0  cdecl, ret 0
 * The trace texts and the error codes are the original's. The SEH frames (fs:[0]) of the original are not reproduced:
 * they only restore the frame around the C++ calls, which do not throw here.
 */
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/Win32User.hpp"

namespace engine::gfxengine {

namespace {

/* the original helpers of the render setup (conventions in GfxEngineGlobals.hpp) */
inline void ValidateRenderConfig(const SGfxRenderConfiguration *cfg)                    /* 0x18C10520, cdecl */
{ ((void(CC_CDECL *)(const SGfxRenderConfiguration *))0x18C10520)(cfg); }
inline bool IsHardwareRenderingAvailable(IGfxEngine *self)                              /* 0x18C07720, thiscall */
{ return ((bool(CC_THISCALL *)(IGfxEngine *))0x18C07720)(self); }
inline void InitHardwareStep()                                                         /* 0x18C119D0, cdecl */
{ ((void(CC_CDECL *)())0x18C119D0)(); }
inline bool InitRenderStep()                                                           /* 0x18C0F350, cdecl -> bool */
{ return ((bool(CC_CDECL *)())0x18C0F350)(); }
inline void ResetRenderState()                                                         /* 0x18C06D30, cdecl */
{ ((void(CC_CDECL *)())0x18C06D30)(); }
inline void SetRenderWindow(IGfxEngine *self, int a, int b)                           /* 0x18C0F9A0, stdcall, 3 args */
{ ((void(CC_STDCALL *)(IGfxEngine *, int, int))0x18C0F9A0)(self, a, b); }
inline void SetCameraTriangle(IGfxEngine *self, int value)                             /* 0x18C07E00, stdcall, 2 args */
{ ((void(CC_STDCALL *)(IGfxEngine *, int))0x18C07E00)(self, value); }
inline void DeviceUnknown08A40(IGfxEngine *self)                                       /* 0x18C08A40, cdecl */
{ ((void(CC_CDECL *)(IGfxEngine *))0x18C08A40)(self); }
inline bool DeviceDrawMode(GfxDevice *dev, bool bit0)                                  /* 0x18C0DEA0 (bit 0) / 0x18C0DD10, thiscall */
{
    return bit0 ? ((bool(CC_THISCALL *)(GfxDevice *))0x18C0DEA0)(dev)
                : ((bool(CC_THISCALL *)(GfxDevice *))0x18C0DD10)(dev);
}
inline bool DeviceReady(GfxDevice *dev)                                                /* 0x18C0F780, thiscall -> bool */
{ return ((bool(CC_THISCALL *)(GfxDevice *))0x18C0F780)(dev); }
inline bool CreateRenderDevice(GfxDevice *dev)                                         /* 0x18C0D140, thiscall -> bool */
{ return ((bool(CC_THISCALL *)(GfxDevice *))0x18C0D140)(dev); }

/* a new device object, as the original makes it: operator new(0x76C), then the constructor 0x18C0EE50 */
GfxDevice *NewDevice()
{
    void *raw = GfxNew(sizeof(GfxDevice));
    return raw ? (GfxDevice *)DeviceCtor(raw) : NULL;
}

} /* namespace */

/* 0x18C04F80 */
RebuiltGfxEngine::RebuiltGfxEngine()
{
    unk00 = -1;
    unk04 = -1;
    unk0C = -1;
    unk08 = 0;

    /* the DirectDraw global and its flag are cleared (no DirectDraw object exists before the engine is made) */
    GAME_VAR(uint8_t, 0x18C40954) = 0;
    DirectDrawGlobal() = NULL;

    hwError = 0;
    swError = 0;
    renderSetupFlag = 0;
    renderFlag = 0;
    mmxAllowed = 0;
    hwAvailable = 0;
    swAvailable = 0;

    GFX_TRACE("GFX ENGINE: Engine object successfully created.");
}

/* 0x18C0F5F0: the render object. The old device is destroyed and a new one is made; then the common init (NT4) or
 * CreateRenderDevice runs; then the camera step, and when the GUI mode is off the drawing mode and the ready check. */
bool RebuiltGfxEngine::InitRenderObject()
{
    GfxDevice *old = GfxDevice::Current();
    if (old == NULL) {
        GFX_TRACE("GFX ENGINE: Engine is not initialized!");
        ResetRenderState();
        SetRenderWindow(this, 1, 0);
        GFX_TRACE("GFX ENGINE: Init complete.");
        return true;
    }

    DeviceDtor(old);
    GfxDelete(old);
    GfxDevice *dev = NewDevice();
    GfxDevice::Current() = dev;
    if (dev == NULL) {
        GFX_TRACE("GFX ENGINE: Couldn't create gfx engine interface object!");
        return false;
    }

    /* the NT4 flag (the configuration's isNT4) picks the common init or the other creator */
    bool ok = RenderConfig().isNT4 != 0 ? dev->InitCommon() : CreateRenderDevice(dev);
    SetCameraTriangle(this, 0x180000);
    if (!ok)
        return false;
    if (RenderConfig().guiMode != 0)
        return true;

    DeviceUnknown08A40(this);
    if (!DeviceDrawMode(GfxDevice::Current(), (RenderConfig().flags & 1) != 0))
        return false;
    if (!DeviceReady(GfxDevice::Current()))
        return false;
    ResetRenderState();
    SetRenderWindow(this, 1, 0);
    GFX_TRACE("GFX ENGINE: Init complete.");
    return true;
}

/* 0x18C078B0: the software probe. The configuration block is saved, a probe configuration (isNT4, flags 2, no window,
 * the saved mode and size) is installed, the device is made if there is none, and the software creator runs on it
 * when no DirectDraw object exists. The device is destroyed again and the saved block is restored on every exit.
 * The result is stored in swError (+0x20). */
bool RebuiltGfxEngine::IsSoftwareRenderingAvailable()
{
    GfxDevice *dev = GfxDevice::Current();
    if (dev != NULL && (dev->initFlag6F5 != 0 || dev->initFlag6F4 != 0))
        return false;

    SGfxRenderConfiguration saved = RenderConfig();
    SGfxRenderConfiguration probe = {};
    probe.f00 = 0;
    probe.fullscreen = false;
    probe.guiMode = false;
    probe.isNT4 = true;
    probe.flags = 2;
    probe.mode = saved.mode;
    probe.hwnd = NULL;
    probe.width = saved.width;
    probe.height = saved.height;
    RenderConfig() = probe;

    if (dev == NULL) {
        dev = NewDevice();
        GfxDevice::Current() = dev;
        if (dev == NULL) {
            GFX_TRACE("GFX ENGINE: GFX ENGINE: Couldn't create gfx engine interface object!");
            RenderConfig() = saved;
            return false;
        }
    }

    /* the software creator runs only when no DirectDraw object exists yet (otherwise the error code is 0) */
    if (DirectDrawGlobal() == NULL)
        swError = dev->CreateSoftware(saved.fullscreen, saved.hwnd);
    else
        swError = 0;

    /* the probe device is destroyed, the saved configuration is restored */
    dev = GfxDevice::Current();
    if (dev != NULL) {
        DeviceDtor(dev);
        GfxDelete(dev);
    }
    GfxDevice::Current() = NULL;
    RenderConfig() = saved;
    return swError == 0;
}

/* 0x18C05220: IGfxEngine::InitEngine. The configuration is copied to the global block. Then: the hardware check
 * (not with isNT4: error 0x17), the software probe (only when mmx is set: otherwise error 0x16), the reports of both,
 * the hardware object flags, the render step, and the render object. */
bool RebuiltGfxEngine::InitEngine(SGfxRenderConfiguration cfg, bool mmx, int &outSwError, int &outHwError,
                                  int &outHwInfo)
{
    mmxAllowed = mmx ? 1 : 0;
    outHwInfo = 0x1B;

    ValidateRenderConfig(&cfg);
    RenderConfig() = cfg;

    if (cfg.isNT4 != 0) {
        hwError = 0x17;
        outHwError = 0x17;
        hwAvailable = 0;
    } else {
        hwAvailable = IsHardwareRenderingAvailable(this) ? 1 : 0;
        outHwError = (int)hwError;
    }

    if (mmxAllowed != 0) {
        swAvailable = IsSoftwareRenderingAvailable() ? 1 : 0;
        outSwError = (int)swError;
    } else {
        swError = 0x16;
        outSwError = 0x16;
        swAvailable = 0;
    }

    GFX_TRACE(swAvailable ? "GFX ENGINE: Check setup: Software-rendering is possible."
                          : "GFX ENGINE: Check setup: Software-rendering is not possible.");
    GFX_TRACE(hwAvailable ? "GFX ENGINE: Check setup: Hardware-rendering is possible."
                          : "GFX ENGINE: Check setup: Hardware-rendering is not possible.");
    if (hwAvailable == 0 && swAvailable == 0) {
        GFX_TRACE("GFX ENGINE: Check setup: No possible render setup found!");
        return false;
    }

    /* hardware object rendering: the flag 2 of the configuration and the object's own flag (+0x24) */
    GAME_VAR(uint8_t, 0x18C3906B) = 1;
    if ((cfg.flags & 2) != 0 && hwObjectPossible != 0) {
        GAME_VAR(uint8_t, 0x18C3907A) = 1;
        GFX_TRACE("GFX ENGINE: Hardware object rendering enabled.");
    } else {
        GAME_VAR(uint8_t, 0x18C3907A) = 0;
        GFX_TRACE("GFX ENGINE: Hardware object rendering disabled.");
    }
    if (hwObjectPossible != 0) {
        GFX_TRACE("GFX ENGINE: Check setup: Hardware object rendering is possible.");
        outHwInfo = 0;
    } else {
        GFX_TRACE("GFX ENGINE: Check setup: Hardware object rendering is not possible.");
        outHwInfo = 0x1B;
    }

    InitHardwareStep();
    if (!InitRenderStep())
        return false;

    if (hwError == 0 || swError == 0)
        renderFlag = 1;

    /* the configuration must be possible: flag 1 needs hardware, otherwise software is needed */
    if ((cfg.flags & 1) != 0) {
        if (hwAvailable == 0) {
            GFX_TRACE("GFX ENGINE: The requested render configuration is not available!");
            return false;
        }
    } else if (swAvailable == 0) {
        GFX_TRACE("GFX ENGINE: The requested render configuration is not available!");
        return false;
    }

    return InitRenderObject();
}

/* 0x18C05DF0 */
bool RebuiltGfxEngine::IsGuiMode()
{
    return RenderConfig().guiMode != 0;
}

/* 0x18C05E00 */
int RebuiltGfxEngine::GetGfxMode()
{
    return GAME_VAR(int, 0x18C39024);
}

/* 0x18C05E10 */
int RebuiltGfxEngine::GetOutputWidth()
{
    return RenderConfig().width;
}

/* 0x18C05E20 */
int RebuiltGfxEngine::GetOutputHeight()
{
    return RenderConfig().height;
}

/* 0x18C06B30: without a device the answer is true; with one, the flag is read and cleared */
bool RebuiltGfxEngine::IsGfxEngineRebuilded()
{
    GfxDevice *dev = GfxDevice::Current();
    if (dev == NULL)
        return true;
    bool was = dev->flag6FB != 0;
    dev->flag6FB = 0;
    return was;
}

/* 0x18C0FA30: the cursor shape; -1 (no shape set) reads as 0, and 0 is stored back */
int RebuiltGfxEngine::GetCursorShape()
{
    int shape = GAME_VAR(int, 0x18C38FAC);
    if (shape == -1) {
        shape = 0;
        GAME_VAR(int, 0x18C38FAC) = 0;
    }
    return shape;
}

/* 0x18C06D20 */
void RebuiltGfxEngine::EnableIconLayer(bool on)
{
    GAME_VAR(uint8_t, 0x18C39079) = on ? 1 : 0;
}

/* 0x18C06D00 */
void RebuiltGfxEngine::SetIconCallbacks(GfxIconSelectProc select, GfxIconGetProc get)
{
    GAME_VAR(void *, 0x18C76760) = (void *)select;
    GAME_VAR(void *, 0x18C76764) = (void *)get;
}

/* 0x18C06E10 */
void RebuiltGfxEngine::SetReloadCallback(GfxReloadProc proc)
{
    GAME_VAR(void *, 0x18C665C0) = (void *)proc;
}

/* 0x18C06E20 */
void RebuiltGfxEngine::SetOwnerIDCallback(GfxOwnerIdProc proc)
{
    GAME_VAR(void *, 0x18C76768) = (void *)proc;
}

/* 0x18C06B50 */
void RebuiltGfxEngine::SetMiniMapColorCallback(GfxMiniMapColorProc proc)
{
    GAME_VAR(void *, 0x18C737DC) = (void *)proc;
}

/* 0x18C06DB0 */
void RebuiltGfxEngine::SetWidthOfLeftGuiBorder(uint32_t width)
{
    GAME_VAR(uint32_t, 0x18C39028) = width;
}

/* 0x18C06E30 */
void RebuiltGfxEngine::SetTickCounterAddress(void *address)
{
    GAME_VAR(void *, 0x18C40950) = address;
}

/* 0x18C06C00 */
void RebuiltGfxEngine::ForceMiniMapRefresh()
{
    GAME_VAR(uint8_t, 0x18C39078) = 1;
}

/* 0x18C06E40 */
void RebuiltGfxEngine::SetIndexWave1(uint32_t index, uint8_t value)
{
    GAME_VAR(uint8_t, 0x18C66544) = value;
    GAME_VAR(uint32_t, 0x18C66558) = index;
}

/* 0x18C07080 */
void RebuiltGfxEngine::SetIndexBorderstone(uint32_t index, uint8_t value)
{
    GAME_VAR(uint8_t, 0x18C665A0) = value;
    GAME_VAR(uint32_t, 0x18C665A4) = index;
}

/* 0x18C07CA0 */
void RebuiltGfxEngine::SetFoggingUpdateMode(uint32_t mode)
{
    GAME_VAR(uint32_t, 0x18CA11F4) = 0xF;
    GAME_VAR(uint32_t, 0x18C3A510) = mode;
}

/* 0x18C07E90: the x87 code multiplies the integer by the float constants 24.0, 1.65f and 0.03125 (exact powers of two
 * aside), rounds the product to the nearest integer (fistp, ties to even), and shifts the result right by 16.
 * Here the product is a double, so it can differ from the x87 extended product only on exact rounding ties; the value
 * is a screen size, so the product is assumed to fit in 32 bits (the original keeps 64 bits and uses the low 32). */
int32_t RebuiltGfxEngine::GetRenderHeight(int32_t value)
{
    const double product = static_cast<double>(value) * 24.0 * 1.6499999761581421 * 0.03125;
    int32_t t = static_cast<int32_t>(product); /* truncates toward zero */
    const double frac = product - static_cast<double>(t);
    if (frac > 0.5 || (frac == 0.5 && (t & 1)))
        t++;
    else if (frac < -0.5 || (frac == -0.5 && (t & 1)))
        t--;
    return t >> 16;
}

/* 0x18C07C40: the step and the fixed value -50000 are stored first; when the step is unchanged the function ends.
 * Otherwise the fading range widens: 0x18C39080 takes the smaller of itself and 0x18C38700, 0x18C39084 the larger of
 * itself and 0x18C38704; the step is kept at 0x18C40A64 and the dirty flag at 0x18C3906C is set. (signed compares) */
void RebuiltGfxEngine::SetFoggingFadingStep(int32_t step)
{
    GAME_VAR(int32_t, 0x18CA11F4) = step;
    GAME_VAR(uint32_t, 0x18C3A510) = 0xFFFF3CB0u;
    if (step == GAME_VAR(int32_t, 0x18C40A64))
        return;
    int32_t lo = GAME_VAR(int32_t, 0x18C38700);
    if (lo < GAME_VAR(int32_t, 0x18C39080))
        GAME_VAR(int32_t, 0x18C39080) = lo;
    int32_t hi = GAME_VAR(int32_t, 0x18C38704);
    if (hi > GAME_VAR(int32_t, 0x18C39084))
        GAME_VAR(int32_t, 0x18C39084) = hi;
    GAME_VAR(int32_t, 0x18C40A64) = step;
    GAME_VAR(uint8_t, 0x18C3906C) = 1;
}

namespace {

/* the 0x28-byte cursor object of the device (cursor71C, cursor744): the box the cursor is drawn in, read by the
 * cursor drawing code. Field offsets as the code uses them. */
struct CursorBox {
    int32_t unk00;
    int32_t x1;        /* +0x04 */
    int32_t y1;        /* +0x08 */
    int32_t x2;        /* +0x0C */
    int32_t y2;        /* +0x10 */
    int32_t clipLeft;  /* +0x14 */
    int32_t clipTop;   /* +0x18 */
    int32_t srcW;      /* +0x1C */
    int32_t srcH;      /* +0x20 */
    uint8_t flag;      /* +0x24 */
    uint8_t pad[3];
};
static_assert(sizeof(CursorBox) == 0x28, "CursorBox is the 0x28-byte cursor object");

/* 0x18C10290 (thiscall on the cursor object): a 0x18 square around (x, y), clipped to the render size. */
void SetCursorBox(CursorBox *box, int x, int y, bool flag)
{
    const int width = RenderConfig().width;
    const int height = RenderConfig().height;
    box->x1 = x - 8;
    box->y1 = y - 8;
    box->x2 = x + 0x18;
    box->y2 = y + 0x18;
    box->clipLeft = 0;
    box->clipTop = 0;
    box->srcW = 0x20;
    box->srcH = 0x20;
    box->flag = flag ? 1 : 0;
    if (box->y2 > height) {
        const int over = box->y2 - height;
        box->y2 = height;
        box->srcH = 0x20 - over;
    }
    if (box->x2 > width) {
        const int over = box->x2 - width;
        box->x2 = width;
        box->srcW = 0x20 - over;
    }
    if (box->y1 < 0) {
        box->clipTop = -box->y1;
        box->y1 = 0;
    }
    if (box->x1 < 0) {
        box->clipLeft = -box->x1;
        box->x1 = 0;
    }
}

} /* namespace */

/* 0x18C0F9A0: shape 0..0x23 from the cursor handle table; shape out of range does nothing. The cursor is shown or
 * hidden with ShowCursor when the state changes; SetCursor sets the cursor (its result is kept as the current cursor
 * when none was set); the window class cursor is replaced; the shape is kept at 0x18C38FAC. */
void RebuiltGfxEngine::SetCursorShape(bool show, int shape)
{
    if (shape < 0 || shape >= 0x24)
        return;
    uint8_t &shown = GAME_VAR(uint8_t, 0x18C38FA8);
    if (show) {
        if (shown == 0) {
            user32::ShowCursor(1);
            shown = 1;
        }
    } else {
        if (shown != 0) {
            user32::ShowCursor(0);
            shown = 0;
        }
    }
    const HCURSOR handle = (HCURSOR)(uintptr_t)GAME_VAR(uint32_t, 0x18C65DCC + 4u * shape);
    if (GAME_VAR(uint32_t, 0x18C665A8) == 0)
        GAME_VAR(uint32_t, 0x18C665A8) = (uint32_t)(uintptr_t)user32::SetCursor(handle);
    else
        user32::SetCursor(handle);
    user32::SetClassLongA(RenderConfig().hwnd, -12 /* GCL_HCURSOR */, (LONG)(uintptr_t)handle);
    GAME_VAR(int32_t, 0x18C38FAC) = shape;
}

/* 0x18C0FA60: fix = true keeps the cursor at the mouse position (inside the window), in the box chosen by hide;
 * fix = false releases it. The shape is kept in unk08 while the cursor is fixed. */
void RebuiltGfxEngine::FixCursor(bool fix, bool hide)
{
    GfxDevice *dev = GfxDevice::Current();
    if (dev == NULL)
        return;
    const bool fixed = GAME_VAR(uint8_t, 0x18C665B0) != 0;
    if (fixed) {
        if (fix)
            return;
        SetCursorShape(true, unk08);
        SetCursorBox(reinterpret_cast<CursorBox *>(dev->cursor71C), 0, 0, false);
        SetCursorBox(reinterpret_cast<CursorBox *>(dev->cursor744), 0, 0, false);
        GAME_VAR(uint8_t, 0x18C665B0) = 0;
        return;
    }
    if (!fix)
        return;
    POINT pt = {0, 0};
    user32::GetCursorPos(&pt);
    user32::ScreenToClient(RenderConfig().hwnd, &pt);
    CursorBox *box = reinterpret_cast<CursorBox *>(hide ? dev->cursor744 : dev->cursor71C);
    SetCursorBox(box, pt.x, pt.y, true);
    unk08 = GetCursorShape();
    SetCursorShape(false, unk08);
    GAME_VAR(uint8_t, 0x18C665B0) = 1;
}

/* 0x18C0F850: the frame. A minimised window or the 0x18C40A5C flag ends with success. Without the device, or with
 * flag718 set, it ends with failure. With renderSetupFlag clear, the frame goes to the original blit 0x18C0EA50.
 * Otherwise the render surface (finalRenderSurface, 0 to w x h, w and h capped at 640 x 480) is blitted to the primary surface
 * (primarySurface) at (0x18C38FE0, 0x18C38FE4): IDirectDrawSurface::Blt through the wrapper's slot 0x14, DDBLT_WAIT, with the
 * global DDBLTFX at 0x18C66490. A failed blit is reported. */
bool RebuiltGfxEngine::ShowFrame()
{
    if (user32::IsIconic(RenderConfig().hwnd))
        return true;
    if (GAME_VAR(uint32_t, 0x18C40A5C) != 0)
        return true;
    GfxDevice *dev = GfxDevice::Current();
    if (dev == NULL) {
        GFX_TRACE("GFX ENGINE: Call to ShowFrame without initializing the engine!");
        return false;
    }
    if (dev->flag718 != 0)
        return false;
    if (renderSetupFlag == 0)
        return DeviceRenderFrame(dev);
    if (dev->finalRenderSurface == NULL || dev->primarySurface == NULL) {
        /* the original passes the engine pointer as the error code on this path */
        ReportError((uint32_t)(uintptr_t)this, "BlitFinalRenderSurfaceToPrimary");
        return false;
    }
    uint32_t w = (uint32_t)RenderConfig().width;
    if (w >= 0x280)
        w = 0x280;
    uint32_t h = (uint32_t)RenderConfig().height;
    if (h >= 0x1E0)
        h = 0x1E0;
    const int32_t x0 = GAME_VAR(int32_t, 0x18C38FE0);
    const int32_t y0 = GAME_VAR(int32_t, 0x18C38FE4);
    const RECT src = {0, 0, (LONG)w, (LONG)h};
    const RECT dst = {x0, y0, x0 + (LONG)w, y0 + (LONG)h};
    void **vt = *(void ***)dev->primarySurface;
    const uint32_t hr = ((uint32_t(CC_THISCALL *)(void *, const RECT *, void *, const RECT *, uint32_t, void *))vt[0x14 / 4])(
        dev->primarySurface, &dst, dev->finalRenderSurface, &src, 0x200 /* DDBLT_WAIT */, (void *)(uintptr_t)0x18C66490);
    if (hr != 0) {
        ReportError(hr, "BlitFinalRenderSurfaceToPrimary");
        return false;
    }
    return true;
}

/* 0x18C0FC90: whether display mode 0..4 can be set. The video memory must hold the frame buffer of the surface (bits
 * per pixel from the surface, size from the surface) besides the mode's amount (0x1C2000, 0x2BF200, 0x480000, 0x780000;
 * 0xAFC800 for mode 4), with a margin of 0xC350 and the extra 0x5CC600 or 0x173180 when the device flags say so. The
 * display modes are enumerated first (DirectDraw EnumDisplayModes with 0x18C10180 on the NT4 flag, the surface's slot
 * 0x20 with 0x18C100A0 otherwise); the result of each mode is kept in the device (resolutionPossible). */
bool RebuiltGfxEngine::IsResolutionPossible(int mode)
{
    if (mode < 0 || mode >= 5)
        return false;
    GfxDevice *dev = GfxDevice::Current();
    if (dev == NULL)
        return false;
    if (dev->dd == NULL && dev->initFlag6F5 == 0 && dev->initFlag6F4 == 0)
        return false;

    void **ddVt = *(void ***)dev->dd;
    uint8_t caps[0x17C] = {};
    *(uint32_t *)caps = 0x17C; /* dwSize of DDCAPS */
    uint32_t hr = ((uint32_t(CC_STDCALL *)(void *, void *, void *))ddVt[0x2C / 4])(dev->dd, caps, NULL);
    if (hr != 0) {
        ReportError(hr, "GetCapabilities");
        return false;
    }

    uint32_t bpp = 16;
    void **primVt = *(void ***)dev->primarySurface;
    hr = ((uint32_t(CC_THISCALL *)(void *, uint32_t *))primVt[0x38 / 4])(dev->primarySurface, &bpp);
    if (hr != 0) {
        ReportError(hr, "GetBitDepthWhileResChecking");
        return false;
    }
    uint32_t w = 0, h = 0;
    hr = ((uint32_t(CC_THISCALL *)(void *, uint32_t *, uint32_t *))primVt[0x3C / 4])(dev->primarySurface, &w, &h);
    if (hr != 0) {
        ReportError(hr, "GetSurfaceSizeWhileResChecking");
        return false;
    }

    /* bytes per pixel (rounded up to whole bytes), times the surface size */
    const int32_t bpp32 = (int32_t)bpp;
    const int32_t bytesPerPixel = (bpp32 + ((bpp32 < 0) ? 7 : 0)) >> 3;
    const int32_t frameBytes = bytesPerPixel * (int32_t)w * (int32_t)h;
    const uint32_t total = *(uint32_t *)(caps + 0x3C); /* dwVidMemTotal */
    int32_t free = (int32_t)(total + (uint32_t)frameBytes - 0xEB988u);
    if (dev->initFlag6F5 != 0)
        free -= (dev->flag719 != 0) ? 0x5CC600 : 0x173180;
    static const int32_t kModeBytes[4] = {0x1C2000, 0x2BF200, 0x480000, 0x780000};
    free -= (mode <= 3) ? kModeBytes[mode] : 0xAFC800;
    if (free < 0xC350) {
        GFX_TRACE("GFX ENGINE: Not enough video memory for requested mode!");
        return false;
    }

    /* the display modes, enumerated once; the callback fills resolutionPossible */
    if (RenderConfig().isNT4) {
        hr = ((uint32_t(CC_STDCALL *)(void *, uint32_t, void *, void *, void *))ddVt[0x20 / 4])(
            dev->dd, 0, NULL, NULL, (void *)(uintptr_t)0x18C10180);
    } else {
        void **surfVt = *(void ***)dev->surface34;
        hr = ((uint32_t(CC_THISCALL *)(void *, uint32_t, void *, void *, void *))surfVt[0x20 / 4])(
            dev->surface34, 2, NULL, NULL, (void *)(uintptr_t)0x18C100A0);
    }
    if (hr != 0) {
        ReportError(hr, "EnumeratingDisplayModes");
        return false;
    }
    return dev->resolutionPossible[mode] != 0;
}

/* 0x18C0FA50 */
bool RebuiltGfxEngine::IsCursorVisible()
{
    return GAME_VAR(uint8_t, 0x18C38FA8) != 0;
}

/* 0x18C0FB40 */
bool RebuiltGfxEngine::IsCursorFixed()
{
    return GAME_VAR(uint8_t, 0x18C665B0) != 0;
}

/* 0x18C05CA0: without renderFlag the answer is false; with it, the configuration's flag bit 0 */
bool RebuiltGfxEngine::IsHardwareEngine()
{
    if (renderFlag == 0)
        return false;
    return (RenderConfig().flags & 1) != 0;
}

/* 0x18C02010 */
bool RebuiltGfxEngine::IsHardwareRenderingPossible()
{
    return hwAvailable != 0;
}

/* 0x18C02020 */
bool RebuiltGfxEngine::IsSoftwareRenderingPossible()
{
    return swAvailable != 0;
}

} /* namespace engine::gfxengine */

/*
 * RebuiltGfxEngine_RenderFrame.cpp - IGfxEngine::RenderFrame of GfxEngine.dll as a method of RebuiltGfxEngine
 * (declaration in RebuiltGfxEngine.hpp, to be added by the integrator).
 *   RenderFrame  0x18C055C0  stdcall, ret 0xC (this, bool forceRedraw, bool landscapeChanged)
 * The function draws the frame into the final render surface: the landscape (full or delta), the blit of the landscape
 * surface, the camera window, the minimap and the two cursors. It does not show the frame (ShowFrame does).
 */
#include "s4.h"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/Win32User.hpp"

namespace engine::gfxengine {

namespace {

constexpr uint32_t kSurfaceLost = 0x887601C2u;      /* DDERR_SURFACELOST */
constexpr uint32_t kBlitKeySource = 0x8000u;        /* the flags of the two minimap blits (DDBLT_KEYSRC) */
constexpr uint32_t kFlagByteHardware = 0x40;        /* bit 6 of the low flag byte of the render configuration */

/* globals; the names come from their use here */
inline uint32_t &ReinitCountdown()      { return GAME_VAR(uint32_t, 0x18C40A5C); } /* frames skipped after a reinit */
inline uint8_t  &WasMinimized()         { return GAME_VAR(uint8_t, 0x18C40A60); }
inline uint8_t  &FrameViewChanged()     { return GAME_VAR(uint8_t, 0x18C3906A); }
inline uint8_t  &FrameDeltaChanged()    { return GAME_VAR(uint8_t, 0x18C3906C); }
inline uint8_t  &FrameScrolled()        { return GAME_VAR(uint8_t, 0x18C3906E); }
inline uint8_t  &FrameCameraScrolled()  { return GAME_VAR(uint8_t, 0x18C3906F); }
inline uint32_t &LandscapeArgX()        { return GAME_VAR(uint32_t, 0x18C39014); } /* the two arguments of the draws */
inline uint32_t &LandscapeArgY()        { return GAME_VAR(uint32_t, 0x18C39018); }
inline int32_t  &FrameRowMin()          { return GAME_VAR(int32_t, 0x18C39080); }
inline int32_t  &FrameRowMax()          { return GAME_VAR(int32_t, 0x18C39084); }
inline int32_t  &CameraRectX()          { return GAME_VAR(int32_t, 0x18C39040); }  /* the camera window on screen */
inline int32_t  &CameraRectY()          { return GAME_VAR(int32_t, 0x18C39044); }
inline int32_t  &CameraRectWidth()      { return GAME_VAR(int32_t, 0x18C39048); }
inline int32_t  &CameraRectHeight()     { return GAME_VAR(int32_t, 0x18C3904C); }
inline uint32_t &CameraArgX()           { return GAME_VAR(uint32_t, 0x18C39030); } /* the arguments of the camera draw */
inline uint32_t &CameraArgY()           { return GAME_VAR(uint32_t, 0x18C39034); }
inline int32_t  &FrameViewOriginX()     { return GAME_VAR(int32_t, 0x18C38FF0); }
inline int32_t  &FrameViewOriginY()     { return GAME_VAR(int32_t, 0x18C38FF4); }
inline uint32_t &ViewScaleBits()        { return GAME_VAR(uint32_t, 0x18C3A508); } /* floats, moved as dwords */
inline uint32_t &CameraScaleBits()      { return GAME_VAR(uint32_t, 0x18C3A50C); }
inline uint32_t &ObjectPassValue()      { return GAME_VAR(uint32_t, 0x18C407A0); } /* set for the camera object draw */
inline uint32_t &MainScaleBits()        { return GAME_VAR(uint32_t, 0x18C39060); } /* SetTriangleSize writes it */
inline uint32_t &SmallViewScaleBits()   { return GAME_VAR(uint32_t, 0x18C39064); } /* SetCameraTriangleSize writes it */
inline uint8_t  &FrameMiniMapOn()       { return GAME_VAR(uint8_t, 0x18C3906D); }
inline uint8_t  &MiniMapRefresh()       { return GAME_VAR(uint8_t, 0x18C39078); }
inline RECT     &MiniMapSourceRect()    { return GAME_VAR(RECT, 0x18C386F0); }
inline RECT     &MiniMapScreenRect()    { return GAME_VAR(RECT, 0x18C40940); }

/* device fields that GfxDevice keeps in its unnamed ranges */
inline void *DeviceCameraSurface(GfxDevice *dev)   /* +0x144: the camera window is drawn only with it */
{ return *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(dev) + 0x144); }
inline uint32_t DeviceField6FC(GfxDevice *dev)     /* +0x6FC: nonzero switches ObjectPassValue for the camera */
{ return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(dev) + 0x6FC); }

/* surface wrapper calls (vtable of the wrapper, thiscall) */
/* slot 2 (+0x08), ret 0: IsLost */
inline uint32_t SurfaceIsLost(GfxSurface *surface)
{ return (*reinterpret_cast<uint32_t(CC_THISCALL *const *const *)(GfxSurface *)>(surface))[2](surface); }
/* slot 5 (+0x14), ret 0x14: blit (destination rectangle, source surface, source rectangle, flags, effects) */
typedef uint32_t(CC_THISCALL *SurfaceBlitFn)(GfxSurface *, RECT *, GfxSurface *, RECT *, uint32_t, void *);
inline uint32_t SurfaceBlit(GfxSurface *surface, RECT *dst, GfxSurface *src, RECT *srcRect, uint32_t flags)
{ return (*reinterpret_cast<const SurfaceBlitFn *const *>(surface))[5](surface, dst, src, srcRect, flags, NULL); }

/* BBSupportTracePrintF with level 0 (GFX_TRACE uses level 1) */
inline void TraceFrame(const char *text) { ((GfxTraceFn)IAT_PTR(0x18C31000))(0, text); }

inline uint32_t TickCount() { return ((uint32_t(CC_STDCALL *)())IAT_PTR(0x18C31040))(); } /* KERNEL32 GetTickCount */

/* original helpers, called at their addresses */
inline bool SetupRenderObject(IGfxEngine *self)                  /* 0x18C0F5F0, cdecl */
{ return ((bool(CC_CDECL *)(IGfxEngine *))0x18C0F5F0)(self); }
inline bool DrawGuiFrame()                                       /* 0x18C08560, no arguments (name is a GUESS) */
{ return ((bool(CC_CDECL *)())0x18C08560)(); }
inline uint8_t DrawLandscapeFull(uint32_t x, uint32_t y)         /* 0x18C230F0, cdecl */
{ return ((uint8_t(CC_CDECL *)(uint32_t, uint32_t))0x18C230F0)(x, y); }
inline uint8_t DrawLandscapeDelta(uint32_t x, uint32_t y)        /* 0x18C25610, cdecl */
{ return ((uint8_t(CC_CDECL *)(uint32_t, uint32_t))0x18C25610)(x, y); }
inline uint8_t DrawCameraLandscape(uint32_t x, uint32_t y)       /* 0x18C2C240, cdecl */
{ return ((uint8_t(CC_CDECL *)(uint32_t, uint32_t))0x18C2C240)(x, y); }
inline void DrawObjects(uint32_t mainView)                       /* 0x18C11BB0, cdecl, one argument */
{ ((void(CC_CDECL *)(uint32_t))0x18C11BB0)(mainView); }
inline void SwapViewState(uint32_t toCamera)                     /* 0x18C05420, cdecl, one argument (a byte) */
{ ((void(CC_CDECL *)(uint32_t))0x18C05420)(toCamera); }
inline void SetDeviceViewport(GfxDevice *dev, int32_t x, int32_t y, int32_t width, int32_t height)
{ ((void(CC_THISCALL *)(GfxDevice *, int32_t, int32_t, int32_t, int32_t))0x18C0E910)(dev, x, y, width, height); }
                                                                 /* 0x18C0E910, thiscall, ret 0x10 */
inline void FrameStep10EC0() { ((void(CC_CDECL *)())0x18C10EC0)(); } /* 0x18C10EC0, no arguments */
inline void FrameStep11720() { ((void(CC_CDECL *)())0x18C11720)(); } /* 0x18C11720, no arguments */
inline void FrameStep10C90() { ((void(CC_CDECL *)())0x18C10C90)(); } /* 0x18C10C90, no arguments */
inline void FrameStep10920() { ((void(CC_CDECL *)())0x18C10920)(); } /* 0x18C10920, no arguments */
inline void FrameStep11B10() { ((void(CC_CDECL *)())0x18C11B10)(); } /* 0x18C11B10, no arguments */
inline void DrawTemporaryText() { ((void(CC_CDECL *)())0x18C075D0)(); } /* 0x18C075D0, no arguments */
inline uint32_t BlitFrameCursor(void *cursor, GfxSurface *target) /* 0x18C104E0, thiscall, ret 4 */
{ return ((uint32_t(CC_THISCALL *)(void *, GfxSurface *))0x18C104E0)(cursor, target); }

} /* namespace */

/* 0x18C055C0: RenderFrame (stdcall, ret 0xC; this, forceRedraw, landscapeChanged). forceRedraw asks for a full
 * landscape draw; landscapeChanged asks for the blit of the landscape surface where it is otherwise skipped (bit 6 of the
 * configuration's flag byte). */
bool RebuiltGfxEngine::RenderFrame(uint8_t forceRedraw, uint8_t landscapeChanged)
{
    engine::SGfxRenderConfiguration &cfg = RenderConfig();
    /* the bytes of the configuration that the original tests as bytes */
    const volatile uint8_t &fullscreenByte = *reinterpret_cast<const volatile uint8_t *>(&cfg.fullscreen);
    const volatile uint8_t &guiModeByte = *reinterpret_cast<const volatile uint8_t *>(&cfg.guiMode);
    const volatile uint8_t &flagByte = *reinterpret_cast<const volatile uint8_t *>(&cfg.flags);

    /* 0x18C055C0..0x18C055F9: minimized window */
    if (user32::IsIconic(cfg.hwnd)) {
        GfxDevice *dev = GfxDevice::Current();
        WasMinimized() = 1;
        dev->flag718 = 1;       /* bug of the original kept: no NULL check of the device */
        return true;
    }

    GfxDevice *dev = GfxDevice::Current();
    if (dev == NULL) {
        TraceFrame("GFX ENGINE: Call to RenderFrame without initializing the engine!");
        return false;
    }

    /* 0x18C05620..0x18C05654: the countdown after a reinitialization */
    if (ReinitCountdown() != 0) {
        if (WasMinimized() != 0) {
            WasMinimized() = 0;
            dev->flag6FB = 1;
            dev = GfxDevice::Current();
        }
        uint32_t left = ReinitCountdown() - 1;
        ReinitCountdown() = left;
        if (left != 0)
            return true;
    }

    /* 0x18C0565A..0x18C05714: rendering was stopped: reinitialize the renderer */
    if (dev->flag718 != 0 && dev != NULL) {
        if (fullscreenByte != 0) {
            dev->flag718 = 0;
            TraceFrame("GFX ENGINE: Continue with rendering...");
            if (fullscreenByte != 0 && GfxDevice::Current()->flag718 != 0)
                return true;
        }
        if (!SetupRenderObject(this)) {
            TraceFrame("GFX ENGINE: Problem while reinitializing the renderer!");
            return false;
        }
        GfxDevice::Current()->flag718 = 0;
        GfxDevice *fresh = GfxDevice::Current();
        FrameViewChanged() = 1;
        LayerFullRedraw() = 1;
        ReinitCountdown() = 0xE;
        fresh->flag6FB = 1;
        return true;
    }

    /* 0x18C05717..0x18C05742: the GUI mode */
    if (guiModeByte != 0) {
        if (DrawGuiFrame())
            return true;
        GfxDevice::Current()->flag718 = 1;
        return true;
    }

    TickCount();    /* the result is not used */

    /* status is the original's edi: the last draw or blit result; the function returns status == 0 at the end */
    uint32_t status = 1;
    uint8_t blitWanted = landscapeChanged;

    /* 0x18C0574D..0x18C057A3: the full landscape draw */
    bool full;
    if (forceRedraw != 0) {
        FrameViewChanged() = 1;
        LayerFullRedraw() = 1;
        full = true;
    } else {
        full = LayerFullRedraw() != 0 || FrameScrolled() != 0;
    }
    if (full) {
        uint32_t y = LandscapeArgY();
        uint32_t x = LandscapeArgX();
        status = DrawLandscapeFull(x, y);
        blitWanted = 1;
        if (status == 0) {
            ReportError(0, "RenderLandscape");
            GfxDevice::Current()->flag718 = 1;
            return true;
        }
    }

    /* 0x18C057A3..0x18C057F6: the delta draw */
    uint8_t delta = FrameDeltaChanged();
    FrameScrolled() = 0;
    LayerFullRedraw() = 0;
    if (delta != 0) {
        uint32_t y = LandscapeArgY();
        uint32_t x = LandscapeArgX();
        status = DrawLandscapeDelta(x, y);
        blitWanted = 1;
    }
    if (status == 0) {
        ReportError(0, "RenderLandscapeDelta");
        GfxDevice::Current()->flag718 = 1;
        return true;
    }

    /* 0x18C05805..0x18C0586C: the landscape surface to the final surface, then the objects */
    uint8_t hwByte = flagByte;
    FrameDeltaChanged() = 0;
    FrameRowMin() = 0x7D0;
    FrameRowMax() = -1;
    if ((hwByte & kFlagByteHardware) == 0 || blitWanted != 0) {
        GfxDevice *d = GfxDevice::Current();
        status = SurfaceBlit(d->finalRenderSurface, NULL, d->landscapeSurface, NULL, 0);
        if (status != 0) {
            ReportError(status, "BlitLandscapeSurfaceToFinal");
            GfxDevice::Current()->flag718 = 1;
            return false;
        }
        GfxDevice::Current()->reserved71B = 1;
        DrawObjects(0);
    }

    /* 0x18C0586F..0x18C05A03: the camera window */
    dev = GfxDevice::Current();
    if (DeviceCameraSurface(dev) != NULL && CameraRectWidth() > 0 && dev->finalRenderSurface != NULL) {
        int32_t width = CameraRectWidth();
        int32_t x = CameraRectX();
        int32_t y = CameraRectY();
        FrameViewChanged() = 1;
        int32_t height = CameraRectHeight();
        RECT window;
        window.left = x;
        window.top = y;
        window.right = static_cast<int32_t>(static_cast<uint32_t>(x) + static_cast<uint32_t>(width));
        window.bottom = static_cast<int32_t>(static_cast<uint32_t>(y) + static_cast<uint32_t>(height));
        SetDeviceViewport(dev, x, y, width, height);

        int32_t originY = CameraRectY();
        uint32_t viewScale = ViewScaleBits();
        int32_t originX = CameraRectX();
        FrameViewOriginY() = originY;
        uint32_t argY = CameraArgY();
        uint32_t argX = CameraArgX();
        FrameViewOriginX() = originX;
        ViewScaleBits() = CameraScaleBits();
        uint8_t drawn = DrawCameraLandscape(argX, argY);
        ViewScaleBits() = viewScale;
        FrameViewOriginX() = 0;
        FrameViewOriginY() = 0;
        if (drawn == 0) {
            ReportError(0, "RenderCamWindow");
            GfxDevice::Current()->flag718 = 1;
            return false;
        }

        GfxDevice *d = GfxDevice::Current();
        status = SurfaceBlit(d->finalRenderSurface, &window, d->landscapeSurface, &window, 0);
        if (status != 0) {
            ReportError(status, "BlitNewCameraSurfaceToBuffer");
            GfxDevice::Current()->flag718 = 1;
            return false;
        }

        FrameCameraScrolled() = 0;
        FrameViewChanged() = 0;
        SwapViewState(1);
        d = GfxDevice::Current();
        if (d != NULL && DeviceField6FC(d) != 0)
            ObjectPassValue() = MainScaleBits();
        DrawObjects(1);
        d = GfxDevice::Current();
        if (d != NULL && DeviceField6FC(d) != 0)
            ObjectPassValue() = SmallViewScaleBits();
        SwapViewState(0);
        int32_t screenHeight = cfg.height;
        int32_t screenWidth = cfg.width;
        SetDeviceViewport(GfxDevice::Current(), 0, 0, screenWidth, screenHeight);
    }

    TickCount();    /* the result is not used */

    /* 0x18C05A0A..0x18C05BBF: the minimap */
    if (FrameMiniMapOn() != 0) {
        bool lost = SurfaceIsLost(GfxDevice::Current()->minimapSurface) == kSurfaceLost
                    || SurfaceIsLost(GfxDevice::Current()->minimapAreaSurface) == kSurfaceLost;
        if (MiniMapRefresh() != 0) {
            if (lost) {
                GfxDevice::Current()->flag718 = 1;
                return true;
            }
            MiniMapRefresh() = 0;
            FrameStep10EC0();
            FrameStep11720();
        } else if (lost) {
            GfxDevice::Current()->flag718 = 1;
            return true;
        }
        FrameStep10C90();
        FrameStep10920();
        FrameStep11B10();

        RECT src = MiniMapSourceRect();
        uint8_t hw = flagByte;
        RECT dst = MiniMapScreenRect();
        if ((hw & kFlagByteHardware) == 0) {
            int32_t screenHeight = cfg.height;
            int32_t screenWidth = cfg.width;
            /* a minimap that starts below and right of the screen is not blitted; the status test below is shared */
            if (!(dst.top > screenHeight && dst.left > screenWidth)) {
                if (dst.bottom > screenHeight) {
                    uint32_t over = static_cast<uint32_t>(dst.bottom) - static_cast<uint32_t>(screenHeight);
                    dst.bottom = static_cast<int32_t>(static_cast<uint32_t>(dst.bottom) - over);
                    src.bottom = static_cast<int32_t>(static_cast<uint32_t>(src.bottom) - over);
                }
                if (dst.right > screenWidth) {
                    uint32_t over = static_cast<uint32_t>(dst.right) - static_cast<uint32_t>(screenWidth);
                    dst.right = static_cast<int32_t>(static_cast<uint32_t>(dst.right) - over);
                    src.right = static_cast<int32_t>(static_cast<uint32_t>(src.right) - over);
                }
                GfxDevice *d = GfxDevice::Current();
                status = SurfaceBlit(d->finalRenderSurface, &dst, d->minimapSurface, &src, kBlitKeySource);
                if (status == 0) {
                    d = GfxDevice::Current();
                    status = SurfaceBlit(d->finalRenderSurface, &dst, d->minimapAreaSurface, &src, kBlitKeySource);
                }
            }
            if (status != 0) {
                ReportError(status, "BlitMiniMap");
                return false;   /* unlike the other blit errors, flag718 is not set */
            }
        }
    }

    /* 0x18C05BC2..0x18C05C39: the temporary text and the cursors */
    DrawTemporaryText();
    dev = GfxDevice::Current();
    uint32_t hr = BlitFrameCursor(dev->cursor71C, dev->finalRenderSurface);
    if (hr != 0)
        ReportError(hr, "BlitMoveCursor");
    hr = BlitFrameCursor(dev->cursor744, dev->finalRenderSurface);
    dev->reserved71B = 1;
    if (hr != 0)
        ReportError(hr, "BlitZoomCursor");

    if (!DrawGuiFrame())
        GfxDevice::Current()->flag718 = 1;

    /* bug of the original kept: false when no blit replaced the initial status (bit 6 set, landscapeChanged 0, no full
     * or delta draw, no camera window; the minimap block is skipped with bit 6 set) */
    return status == 0;
}

} /* namespace engine::gfxengine */

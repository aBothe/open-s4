/*
 * GfxDevice_CreateRenderDevice.cpp - 0x18C0D140 (rebuilt): the render device creation of the GfxEngine (thiscall on the
 * device object, no stack arguments, bool in al). It is the "Interface 7" sibling of GfxDevice::InitCommon (0x18C0C5C0,
 * "Interface 3"): the same cursors, surfaces, clippers and cleanup order, but
 *   - the DirectDraw object comes from DirectDrawCreateEx (looked up in DDRAW.dll; IID_IDirectDraw7), not from the
 *     DirectDrawCreate thunk;
 *   - QueryInterface(IID_IDirectDraw7) fills the +0x34 slot, and the cooperative level, the display mode and the clippers
 *     are set on that object, not on the DirectDraw object at +0x04;
 *   - the flag at +0x71A is "the FORCE_BLIT bit is clear", not 0;
 *   - the primary surface's landscape argument is "fullscreen and the landscape HW bit".
 * Ported from Exe\GfxEngine.dll; the trace texts, error names, error codes and
 * the order of the side effects are the original's. The COM calls are stdcall with the object pushed.
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include "engine/WinApi.hpp"
#include "s4.h"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxCursor.hpp"
#include "engine/gfxengine/GfxCursorState.hpp"
#include "engine/gfxengine/GfxFrameState.hpp"
#include "engine/gfxengine/GfxPixelState.hpp"
#include "engine/gfxengine/GfxViewState.hpp"
#include "engine/gfxengine/EngineSettings.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"

namespace engine::gfxengine {

namespace {

/* DirectDrawCreateEx (DDRAW.dll, stdcall): (lpGUID, lplpDD, iid, pUnkOuter) */
typedef uint32_t(CC_STDCALL *DirectDrawCreateExFn)(const void *guid, void **dd, const void *iid, void *outer);
/* IDirectDraw7 (stdcall): QueryInterface (slot 0), CreateClipper (slot 4), SetCooperativeLevel (20), SetDisplayMode (21) */
typedef uint32_t(CC_STDCALL *QueryInterfaceFn)(void *self, const void *riid, void **ppv);
typedef uint32_t(CC_STDCALL *DDCreateClipperFn)(void *self, uint32_t flags, void *clipper, void *outer);
typedef uint32_t(CC_STDCALL *DDCoopFn)(void *self, void *hwnd, uint32_t flags);
/* SetDisplayMode(width, height, bpp, refresh rate, flags): five arguments after the object, all pushed by the original */
typedef uint32_t(CC_STDCALL *DDModeFn)(void *self, uint32_t w, uint32_t h, uint32_t bpp, uint32_t refresh, uint32_t flags);
/* IDirectDrawClipper (stdcall): SetHWnd (slot 8) */
typedef uint32_t(CC_STDCALL *ClipSetHWndFn)(void *self, uint32_t flags, void *hwnd);

inline void **VT(void *obj) { return *(void ***)obj; }

/* IID_IDirectDraw7 ({15E65EC0-3B9C-11D2-B92F-00609797EA5B}) as the original has it at 0x18C355E8 */
inline const void *IID_IDirectDraw7Address() { return constants::kIidDirectDraw7; }

/* the cursor ids loaded into GfxCursorState::Cursors() (the original's order) */
const uint32_t kCursorIds[GfxCursorState::kCursorCount] = {
    0x65, 0x66, 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x80,
    0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F, 0x90, 0x91, 0x92, 0x93,
};

inline uint32_t Fullscreen() { return (uint8_t)RenderConfig().fullscreen; }
inline bool NT4() { return (uint8_t)RenderConfig().isNT4 != 0; }
/* the target of the surface creations: the DirectDraw object for NT4, else the device's surface at +0x34 */
inline void *Target(GfxDevice *dev) { return NT4() ? (void *)dev->dd : (void *)dev->surface34; }
inline GfxCursor *CursorAt(uint8_t *storage) { return reinterpret_cast<GfxCursor *>(storage); }

} /* namespace */

/* 0x18C0D140: the render device creation. The device (this) is the object at 0x18C664F4. */
bool GfxDevice::CreateRenderDevice()
{
    GFX_TRACE("GFX ENGINE: Begin common init. Mode: Interface 7.");
    if (this->initFlag6F5 != 0 || this->initFlag6F4 != 0) {
        GFX_TRACE("GFX ENGINE: INIT COMMON: Engine is already initialized!");
        return true;
    }

    /* the flags of the common init: texture HQ (bit 2), and "not FORCE_BLIT" (bit 5, read as a byte in the original) */
    this->flag719 = RenderConfig().Has(engine::GfxConfigFlags::TextureHq) ? 1 : 0;
    this->flag71A = RenderConfig().Has(engine::GfxConfigFlags::ForceBlit) ? 0 : 1;

    /* a cursor of a previous init is put back on the window class */
    uint32_t oldCursor = GfxCursorState::ClassCursor();
    if (oldCursor != 0) {
        engine::winapi::user32::SetClassLongA(RenderConfig().hwnd, -12 /* GCL_HCURSOR */, (LONG)oldCursor);
        engine::winapi::user32::SetCursor((HCURSOR)(uintptr_t)oldCursor);
        GfxCursorState::ClassCursor() = 0;
    }

    /* the 36 cursors from the instance handle */
    GfxCursorState::CursorShown() = 1;
    GfxCursorState::CursorClipped() = 0;
    GfxCursorState::Unknown38FAC() = 0xFFFFFFFFu;
    uint32_t *cursors = GfxCursorState::Cursors();
    for (int i = 0; i < GfxCursorState::kCursorCount; i++) {
        cursors[i] = (uint32_t)(uintptr_t)engine::winapi::user32::LoadCursorA((HINSTANCE)(uintptr_t)GfxCursorState::Instance(),
                                                              (LPCSTR)(uintptr_t)kCursorIds[i]);
    }
    for (int i = 0; i < GfxCursorState::kCursorCount; i++) {
        if (cursors[i] == 0) {
            GFX_TRACE("GFX ENGINE: Couldn't create cursors!");
            return false;
        }
    }

    /* the wrapper of the +0x40 surface (created for the common init) */
    GfxFrameState::MiniMapRefresh() = 1;
    this->testSurface = NewSurface(NT4());
    if (this->testSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }

    /* the DirectDraw object: made once by DirectDrawCreateEx from DDRAW.dll, then shared through the global 0x18C40958 */
    if (DirectDrawGlobal() == NULL) {
        HMODULE ddraw = engine::winapi::kernel32::GetModuleHandleA("DDRAW");
        if (ddraw == NULL) {
            GFX_TRACE("GFX ENGINE: Direct Draw is not accessible!");
            return false;
        }
        DirectDrawCreateExFn createEx = (DirectDrawCreateExFn)(uintptr_t)engine::winapi::kernel32::GetProcAddress(ddraw, "DirectDrawCreateEx");
        if (createEx == NULL) {
            GFX_TRACE("GFX ENGINE: DirectDrawCreateEx not found! Interface 7 or higher not available!");
            return false;
        }
        uint32_t hr = createEx(NULL, reinterpret_cast<void **>(&this->dd), IID_IDirectDraw7Address(), NULL);
        if (hr != 0) {
            ReportError(hr, "CreateDirectDrawObject");
            return false;
        }
        DirectDrawGlobal() = this->dd;
    } else {
        this->dd = static_cast<engine::directx::IDirectDraw7 *>(DirectDrawGlobal());
    }

    /* QueryInterface(IID_IDirectDraw7) on the DirectDraw object, into the +0x34 slot; every call below uses that object */
    uint32_t hr = ((QueryInterfaceFn)VT(this->dd)[0])(this->dd, IID_IDirectDraw7Address(),
                                                     reinterpret_cast<void **>(&this->surface34));
    if (hr != 0) {
        ReportError(hr, "QueryInterface");
        return false;
    }
    void *ddObject = this->surface34;

    /* SetCooperativeLevel: exclusive fullscreen (0x11, and the flag 0x18C40954) or 8; the configuration's window */
    uint32_t coop = Fullscreen() != 0 ? 0x11u : 0x08u;
    hr = ((DDCoopFn)VT(ddObject)[0x50 / 4])(ddObject, RenderConfig().hwnd, coop);
    if (Fullscreen() != 0)
        EngineSettings::ExclusiveModeSet() = 1; /* exclusive mode was set */
    if (hr != 0) {
        ReportError(hr, "SetCooperativeLevel");
        return false;
    }

    /* SetDisplayMode in fullscreen: the configuration's size with 16 bits, refresh rate 0, flags 0 */
    if (Fullscreen() != 0) {
        uint32_t width = RenderConfig().width;
        uint32_t height = RenderConfig().height;
        hr = ((DDModeFn)VT(ddObject)[0x54 / 4])(ddObject, width, height, 0x10, 0, 0);
        if (hr != 0) {
            ReportError(hr, "SetDisplayMode");
            GFX_TRACE("GFX ENGINE: Couldn't set the requested resolution of %d x %d.", width, height);
            return false;
        }
    }

    /* the primary surface wrapper, and its CreatePrimarySurface (slot 0x2C); the landscape argument is fullscreen and
     * the landscape HW bit */
    this->primarySurface = NewSurface(NT4());
    if (this->primarySurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    uint32_t primaryFlag = (Fullscreen() != 0 && this->flag71A != 0) ? 1u : 0u;
    uint32_t landscapeOnPrimary = (Fullscreen() != 0 && LandscapeHwBit()) ? 1u : 0u;
    hr = GfxSurfaceCalls::Create(this->primarySurface, Target(this), RenderConfig().width,
                                                   RenderConfig().height, 1, landscapeOnPrimary, 0, GfxPixelState::IsClassOne(), 1, 0, primaryFlag);
    if (hr != 0) {
        ReportError(hr, "CreatePrimarySurface");
        return false;
    }
    if (Fullscreen() != 0)
        GfxSurfaceCalls::Clear(this->primarySurface, 0); /* the result is not checked (original) */

    /* the bit depth of the primary surface: 16 bits are needed */
    uint32_t bitDepth = 0;
    hr = GfxSurfaceCalls::GetBitDepth(this->primarySurface, &bitDepth);
    if (hr != 0) {
        ReportError(hr, "RetrieveBitDepth");
        return false;
    }
    if (bitDepth != 0x10) {
        GFX_TRACE("GFX ENGINE: Primary surface is not 16 bit! Please switch your desktop to HiColor!");
        return false;
    }

    /* the pixel format: its low byte gives the colour class (1 or 2) */
    uint32_t pixelFormat = 0;
    hr = GfxSurfaceCalls::GetPixelFormat(this->primarySurface, &pixelFormat);
    if (hr != 0) {
        ReportError(hr, "RetrievePixelFormatFromPrimarySurface");
        return false;
    }
    GfxPixelState::ColourClass() = (pixelFormat & 0xFF) != 0 ? 1 : 2;

    /* the move cursor surface (+0x148) and its cursor object (+0x71C) */
    this->moveCursorSurface = NewSurface(NT4());
    if (this->moveCursorSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    hr = GfxSurfaceCalls::Create(this->moveCursorSurface, Target(this), 0x20, 0x20, 1, 0, 0,
                                                    GfxPixelState::IsClassOne(), 0, 0, Fullscreen());
    if (hr != 0) {
        ReportError(hr, "CreateMoveCursorSurface");
        return false;
    }
    CursorAt(this->cursor71C)->Load(0x73, this->moveCursorSurface, GfxPixelState::CursorKey());
    GfxSurfaceCalls::SetColorKey(this->moveCursorSurface, 8, GfxPixelState::CursorKeyAddress()); /* colour key, result not checked */

    /* the zoom cursor surface (+0x14C) and its cursor object (+0x744) */
    this->zoomCursorSurface = NewSurface(NT4());
    if (this->zoomCursorSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    hr = GfxSurfaceCalls::Create(this->zoomCursorSurface, Target(this), 0x20, 0x20, 1, 0, 0,
                                                    GfxPixelState::IsClassOne(), 0, 0, Fullscreen());
    if (hr != 0) {
        ReportError(hr, "CreateZoomCursorSurface");
        return false;
    }
    CursorAt(this->cursor744)->Load(0x74, this->zoomCursorSurface, GfxPixelState::CursorKey());
    GfxSurfaceCalls::SetColorKey(this->zoomCursorSurface, 8, GfxPixelState::CursorKeyAddress());

    /* the minimap surface (+0x108), 240 x 160 */
    this->minimapSurface = NewSurface(NT4());
    if (this->minimapSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    hr = GfxSurfaceCalls::Create(this->minimapSurface, Target(this), 0xF0, 0xA0, 1, 0, 0,
                                                    GfxPixelState::IsClassOne(), 0, 0, Fullscreen());
    if (hr != 0) {
        ReportError(hr, "CreateMiniMapSurface");
        return false;
    }
    GfxSurfaceCalls::Clear(this->minimapSurface, 0);
    GfxSurfaceCalls::SetColorKey(this->minimapSurface, 8, GfxPixelState::MiniMapKeyAddress());

    /* the minimap area surface (+0x10C), 240 x 160 */
    this->minimapAreaSurface = NewSurface(NT4());
    if (this->minimapAreaSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    hr = GfxSurfaceCalls::Create(this->minimapAreaSurface, Target(this), 0xF0, 0xA0, 1, 0, 0,
                                                    GfxPixelState::IsClassOne(), 0, 0, Fullscreen());
    if (hr != 0) {
        ReportError(hr, "CreateMiniMapAreaSurface");
        return false;
    }
    hr = GfxSurfaceCalls::Clear(this->minimapAreaSurface, 0);
    if (hr != 0)
        ReportError(hr, "ClearMiniMapSurface"); /* the original goes on */
    hr = GfxSurfaceCalls::SetColorKey(this->minimapAreaSurface, 8, GfxPixelState::MiniMapKeyAddress());
    if (hr != 0)
        ReportError(hr, "SetMiniMapColorKey"); /* the original goes on */

    GFX_TRACE("GFX ENGINE: Size of render surface: %d x %d", RenderConfig().width, RenderConfig().height);

    /* the landscape surface (+0x38) */
    this->landscapeSurface = NewSurface(NT4());
    if (this->landscapeSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    uint32_t renderFlag = LandscapeHwBit() ? 1u : 0u;
    hr = GfxSurfaceCalls::Create(this->landscapeSurface, Target(this), RenderConfig().width,
                                                   RenderConfig().height, 1, renderFlag, 0, GfxPixelState::IsClassOne(), 0, 0,
                                                   Fullscreen());
    if (hr != 0) {
        ReportError(hr, "CreateLandscapeSurface");
        return false;
    }

    /* the final render surface (+0x3C), and its back buffer when the primary surface is fullscreen with the flag */
    this->finalRenderSurface = NewSurface(NT4());
    if (this->finalRenderSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    if (this->flag71A != 0 && Fullscreen() != 0) {
        /* the back buffer of the primary surface is the final surface */
        uint32_t backBuffer = GfxSurfaceCalls::BackBuffer(this->primarySurface);
        GfxSurfaceCalls::SetInner(this->finalRenderSurface, backBuffer);
        if (GfxSurfaceCalls::Inner(this->finalRenderSurface) == NULL) {
            GFX_TRACE("GFX ENGINE: Cannot find backbuffer!");
            return false;
        }
    } else {
        hr = GfxSurfaceCalls::Create(this->finalRenderSurface, Target(this), RenderConfig().width,
                                                       RenderConfig().height, 1, renderFlag, 0, GfxPixelState::IsClassOne(), 0,
                                                       renderFlag, 0);
        if (hr != 0) {
            ReportError(hr, "CreateFinalRenderSurface");
            return false;
        }
    }

    /* the two clippers: CreateClipper on the +0x34 object, SetHWnd, and SetClipper on the primary wrapper */
    hr = ((DDCreateClipperFn)VT(ddObject)[0x10 / 4])(ddObject, 0, &this->primaryClipper, NULL);
    if (hr != 0) {
        ReportError(hr, "CreateClipper1");
        return false;
    }
    hr = ((DDCreateClipperFn)VT(ddObject)[0x10 / 4])(ddObject, 0, &this->clipper2, NULL);
    if (hr != 0) {
        ReportError(hr, "CreateClipper2");
        return false;
    }
    hr = ((ClipSetHWndFn)VT(this->primaryClipper)[0x20 / 4])(this->primaryClipper, 0, RenderConfig().hwnd);
    if (hr != 0) {
        ReportError(hr, "AssignClipper1");
        return false;
    }
    hr = GfxSurfaceCalls::SetClipper(this->primarySurface, this->primaryClipper);
    if (hr != 0) {
        ReportError(hr, "SetClipper1");
        return false;
    }

    /* the vtables of the engine's objects, stored before the trace (the listing's order: stores, then the call) */
    GfxViewState::Table76738() = GFX_ADDR(S4R_mainLift);
    GfxViewState::TwentyFourthPointer() = reinterpret_cast<uintptr_t>(&GfxHardwareState::CacheDivisor());
    GFX_TRACE("GFX ENGINE: Common init ok.");
    return true;
}

/* the thiscall entry the hook installs at 0x18C0D140 (ret 0) */
bool CC_THISCALL S4R_GfxDevice_CreateRenderDevice(GfxDevice *self)
{
    return self->CreateRenderDevice();
}

} /* namespace engine::gfxengine */

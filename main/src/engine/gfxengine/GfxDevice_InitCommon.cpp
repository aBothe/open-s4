/*
 * GfxDevice_InitCommon.cpp - 0x18C0C5C0 (rebuilt): the common init of the GfxEngine device (thiscall, no stack
 * arguments, ret 0). It loads the cursors, creates or reuses the DirectDraw object, sets the cooperative level and the
 * mode, creates the primary, cursor, minimap, landscape and final render surfaces, and the two clippers.
 * Ported from docs\InitEngine-chain.asm.txt; the trace texts, error codes and cleanup order are the original's.
 *
 * Surface wrappers (NewSurface, 0x18C04390): the vtable slots are called by their byte offsets, as in the original
 * (0x2C create, 0x30 colour key, 0x34 pixel format, 0x38 bit depth, 0x10 clear, 0x40 clipper, 0x44..0x4C back buffer).
 * Their argument lists are the original's; the meaning of most of them is not known.
 */
#include "s4.h"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/Win32User.hpp"

namespace engine::gfxengine {

namespace {

#define G_U8(addr) GAME_VAR(uint8_t, addr)
#define G_U32(addr) GAME_VAR(uint32_t, addr)
#define G_FULLSCREEN ((uint8_t)RenderConfig().fullscreen) /* the configuration's fullscreen flag */
#define G_NT4 ((uint8_t)RenderConfig().isNT4)  /* the configuration's isNT4: the DirectDraw object is the target */
#define G_MODE G_U32(0x18C39024)      /* the colour class: 1 or 2, from the primary surface's pixel format */

/* the wrapper calls (thiscall); the 10-argument create is the surface creation of the original */
typedef uint32_t(CC_THISCALL *WrapCreateFn)(void *self, void *target, uint32_t w, uint32_t h, uint32_t a4, uint32_t a5,
                                            uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10);
typedef uint32_t(CC_THISCALL *WrapGetFn)(void *self, uint32_t *out);
typedef uint32_t(CC_THISCALL *WrapSetFn)(void *self, uint32_t a, void *b);
typedef uint32_t(CC_THISCALL *WrapCallFn)(void *self, uint32_t a);
typedef uint32_t(CC_THISCALL *WrapRetFn)(void *self);
typedef uint32_t(CC_THISCALL *CursorInitFn)(void *self, uint32_t id, void *surface, uint32_t value);

/* IDirectDraw (stdcall): CreateClipper (slot 4), SetCooperativeLevel (20), SetDisplayMode (21) */
typedef uint32_t(CC_STDCALL *DDCreateClipperFn)(void *self, uint32_t flags, void *clipper, void *outer);
typedef uint32_t(CC_STDCALL *DDCoopFn)(void *self, void *hwnd, uint32_t flags);
typedef uint32_t(CC_STDCALL *DDModeFn)(void *self, uint32_t w, uint32_t h, uint32_t bpp);
/* IDirectDrawClipper (stdcall): SetHWnd (slot 8) */
typedef uint32_t(CC_STDCALL *ClipSetHWndFn)(void *self, uint32_t flags, void *hwnd);

inline void **VT(void *obj) { return *(void ***)obj; }

/* the cursor ids loaded into 0x18C65DCC.. (36 entries, the original's order) */
const uint32_t kCursorIds[36] = {
    0x65, 0x66, 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x80,
    0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F, 0x90, 0x91, 0x92, 0x93,
};

/* the surface sign of the original: (mode == 1) */
inline uint32_t ModeIsOne() { return G_MODE == 1 ? 1u : 0u; }
/* the cursor value (0x18C38FB0 or 0x18C38FB8 by mode) and the address of the same pair (colour keys) */
inline uint32_t CursorValue() { return G_MODE == 1 ? G_U32(0x18C38FB0) : G_U32(0x18C38FB8); }
inline void *CursorAddress() { return G_MODE == 1 ? (void *)0x18C38FB0 : (void *)0x18C38FB8; }
/* the target of the surface creations: the DirectDraw object for NT4, else the device's surface at +0x34 */
inline void *Target(GfxDevice *dev, void *dd) { return G_NT4 != 0 ? dd : dev->surface34; }

/* the colour key of the minimap surfaces (0x18C665B8) */
inline void *MiniMapKey() { return (void *)0x18C665B8; }

} /* namespace */

/* 0x18C0C5C0: the common init. The device (this) is the object at 0x18C664F4. */
bool GfxDevice::InitCommon()
{
    GFX_TRACE("GFX ENGINE: Begin common init. Mode: Interface 3.");
    if (this->initFlag6F5 != 0 || this->initFlag6F4 != 0) {
        GFX_TRACE("GFX ENGINE: INIT COMMON: Engine is already initialized!");
        return true;
    }

    this->flag71A = 0;
    this->flag719 = (RenderConfig().flags & GFX_CFG_TEXTURE_HQ) != 0 ? 1 : 0;

    /* a cursor of a previous init is put back on the window class */
    uint32_t oldCursor = G_U32(0x18C665A8);
    if (oldCursor != 0) {
        user32::SetClassLongA(RenderConfig().hwnd, -12 /* GCL_HCURSOR */, (LONG)oldCursor);
        user32::SetCursor((HCURSOR)(uintptr_t)oldCursor);
        G_U32(0x18C665A8) = 0;
    }

    /* the 36 cursors from the instance handle */
    G_U8(0x18C38FA8) = 1;
    G_U8(0x18C665B0) = 0;
    G_U32(0x18C38FAC) = 0xFFFFFFFFu;
    for (int i = 0; i < 36; i++) {
        uint32_t cursor = (uint32_t)(uintptr_t)user32::LoadCursorA((HINSTANCE)(uintptr_t)G_U32(0x18C665AC),
                                                                   (LPCSTR)(uintptr_t)kCursorIds[i]);
        G_U32(0x18C65DCC + 4 * i) = cursor;
    }
    for (uint32_t addr = 0x18C65DCC; addr < 0x18C65E5C; addr += 4) {
        if (G_U32(addr) == 0) {
            GFX_TRACE("GFX ENGINE: Couldn't create cursors!");
            return false;
        }
    }

    /* the wrapper of the +0x40 surface (created for the common init) */
    G_U8(0x18C39078) = 1;
    this->testSurface = NewSurface(G_NT4 != 0);
    if (this->testSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }

    /* the DirectDraw object: created once, then shared through the global 0x18C40958 */
    if (DirectDrawGlobal() == NULL) {
        uint32_t hr = DirectDrawCreate(reinterpret_cast<void **>(&this->dd));
        if (hr != 0) {
            ReportError(hr, "CreateDirectDrawObject");
            return false;
        }
        DirectDrawGlobal() = this->dd;
    } else {
        this->dd = static_cast<engine::directx::IDirectDraw7 *>(DirectDrawGlobal());
    }

    /* SetCooperativeLevel: exclusive fullscreen (0x11, and the flag 0x18C40954) or 8; the configuration's window */
    uint32_t coop = G_FULLSCREEN != 0 ? 0x11u : 0x08u;
    uint32_t hr = ((DDCoopFn)VT(this->dd)[0x50 / 4])(this->dd, RenderConfig().hwnd, coop);
    if (G_FULLSCREEN != 0)
        G_U8(0x18C40954) = 1;
    if (hr != 0) {
        ReportError(hr, "SetCooperativeLevel");
        return false;
    }

    /* SetDisplayMode in fullscreen: the configuration's size with 16 bits */
    if (G_FULLSCREEN != 0) {
        uint32_t width = RenderConfig().width;
        uint32_t height = RenderConfig().height;
        hr = ((DDModeFn)VT(this->dd)[0x54 / 4])(this->dd, width, height, 0x10);
        if (hr != 0) {
            ReportError(hr, "SetDisplayMode");
            GFX_TRACE("GFX ENGINE: Couldn't set the requested resolution of %d x %d.", width, height);
            return false;
        }
    }

    /* the primary surface wrapper, and its CreatePrimarySurface (slot 0x2C) */
    this->primarySurface = NewSurface(G_NT4 != 0);
    if (this->primarySurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    uint32_t primaryFlag = (G_FULLSCREEN != 0 && this->flag71A != 0) ? 1u : 0u;
    hr = ((WrapCreateFn)VT(this->primarySurface)[0x2C / 4])(this->primarySurface, Target(this, this->dd), RenderConfig().width,
                                                   RenderConfig().height, 1, 0, 0, ModeIsOne(), 1, 0, primaryFlag);
    if (hr != 0) {
        ReportError(hr, "CreatePrimarySurface");
        return false;
    }
    if (G_FULLSCREEN != 0)
        ((WrapRetFn)VT(this->primarySurface)[0x10 / 4])(this->primarySurface); /* the result is not checked (original) */

    /* the bit depth of the primary surface: 16 bits are needed */
    uint32_t bitDepth = 0;
    hr = ((WrapGetFn)VT(this->primarySurface)[0x38 / 4])(this->primarySurface, &bitDepth);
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
    hr = ((WrapGetFn)VT(this->primarySurface)[0x34 / 4])(this->primarySurface, &pixelFormat);
    if (hr != 0) {
        ReportError(hr, "RetrievePixelFormatFromPrimarySurface");
        return false;
    }
    G_MODE = (pixelFormat & 0xFF) != 0 ? 1 : 2;

    /* the move cursor surface (+0x148) and its cursor object (+0x71C) */
    this->moveCursorSurface = NewSurface(G_NT4 != 0);
    if (this->moveCursorSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    hr = ((WrapCreateFn)VT(this->moveCursorSurface)[0x2C / 4])(this->moveCursorSurface, Target(this, this->dd), 0x20, 0x20, 1, 0, 0,
                                                    ModeIsOne(), 0, 0, G_FULLSCREEN);
    if (hr != 0) {
        ReportError(hr, "CreateMoveCursorSurface");
        return false;
    }
    ((CursorInitFn)0x18C10340)(this->cursor71C, 0x73, this->moveCursorSurface, CursorValue());
    ((WrapSetFn)VT(this->moveCursorSurface)[0x30 / 4])(this->moveCursorSurface, 8, CursorAddress()); /* colour key, result not checked */

    /* the zoom cursor surface (+0x14C) and its cursor object (+0x744) */
    this->zoomCursorSurface = NewSurface(G_NT4 != 0);
    if (this->zoomCursorSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    hr = ((WrapCreateFn)VT(this->zoomCursorSurface)[0x2C / 4])(this->zoomCursorSurface, Target(this, this->dd), 0x20, 0x20, 1, 0, 0,
                                                    ModeIsOne(), 0, 0, G_FULLSCREEN);
    if (hr != 0) {
        ReportError(hr, "CreationZoomCursorSurface");
        return false;
    }
    ((CursorInitFn)0x18C10340)(this->cursor744, 0x74, this->zoomCursorSurface, CursorValue());
    ((WrapSetFn)VT(this->zoomCursorSurface)[0x30 / 4])(this->zoomCursorSurface, 8, CursorAddress());

    /* the minimap surface (+0x108), 240 x 160 */
    this->minimapSurface = NewSurface(G_NT4 != 0);
    if (this->minimapSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    hr = ((WrapCreateFn)VT(this->minimapSurface)[0x2C / 4])(this->minimapSurface, Target(this, this->dd), 0xF0, 0xA0, 1, 0, 0,
                                                    ModeIsOne(), 0, 0, G_FULLSCREEN);
    if (hr != 0) {
        ReportError(hr, "CreateMiniMapSurface");
        return false;
    }
    ((WrapCallFn)VT(this->minimapSurface)[0x10 / 4])(this->minimapSurface, 0);
    ((WrapSetFn)VT(this->minimapSurface)[0x30 / 4])(this->minimapSurface, 8, MiniMapKey());

    /* the minimap area surface (+0x10C), 240 x 160 */
    this->minimapAreaSurface = NewSurface(G_NT4 != 0);
    if (this->minimapAreaSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    hr = ((WrapCreateFn)VT(this->minimapAreaSurface)[0x2C / 4])(this->minimapAreaSurface, Target(this, this->dd), 0xF0, 0xA0, 1, 0, 0,
                                                    ModeIsOne(), 0, 0, G_FULLSCREEN);
    if (hr != 0) {
        ReportError(hr, "CreateMiniMapAreaSurface");
        return false;
    }
    hr = ((WrapCallFn)VT(this->minimapAreaSurface)[0x10 / 4])(this->minimapAreaSurface, 0);
    if (hr != 0)
        ReportError(hr, "ClearMiniMapSurface"); /* the original goes on */
    hr = ((WrapSetFn)VT(this->minimapAreaSurface)[0x30 / 4])(this->minimapAreaSurface, 8, MiniMapKey());
    if (hr != 0)
        ReportError(hr, "SetMiniMapColorKey"); /* the original goes on */

    GFX_TRACE("GFX ENGINE: Size of render surface: %d x %d", RenderConfig().width, RenderConfig().height);

    /* the landscape surface (+0x38), and the back buffer of the final surface (+0x3C) */
    this->landscapeSurface = NewSurface(G_NT4 != 0);
    if (this->landscapeSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }
    uint32_t renderFlag = LandscapeHwBit() != 0 ? 1u : 0u;
    hr = ((WrapCreateFn)VT(this->landscapeSurface)[0x2C / 4])(this->landscapeSurface, Target(this, this->dd), RenderConfig().width,
                                                   RenderConfig().height, 1, renderFlag, 0, ModeIsOne(), 0, 0,
                                                   G_FULLSCREEN);
    if (hr != 0) {
        ReportError(hr, "CreateLandscapeSurface");
        return false;
    }
    this->finalRenderSurface = NewSurface(G_NT4 != 0);
    if (this->finalRenderSurface == NULL) {
        GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
        return false;
    }

    if (this->flag71A != 0 && G_FULLSCREEN != 0) {
        /* the back buffer of the primary surface is the final surface */
        uint32_t backBuffer = ((WrapRetFn)VT(this->primarySurface)[0x4C / 4])(this->primarySurface);
        ((WrapCallFn)VT(this->finalRenderSurface)[0x48 / 4])(this->finalRenderSurface, backBuffer);
        if (((WrapRetFn)VT(this->finalRenderSurface)[0x44 / 4])(this->finalRenderSurface) == 0) {
            GFX_TRACE("GFX ENGINE: Cannot find backbuffer!");
            return false;
        }
    } else {
        /* the final render surface (+0x3C) */
        hr = ((WrapCreateFn)VT(this->finalRenderSurface)[0x2C / 4])(this->finalRenderSurface, Target(this, this->dd), RenderConfig().width,
                                                       RenderConfig().height, 1, renderFlag, 0, ModeIsOne(), 0,
                                                       renderFlag, 0);
        if (hr != 0) {
            ReportError(hr, "CreateFinalRenderSurface");
            return false;
        }
    }

    /* the two clippers: CreateClipper on the DirectDraw object, SetHWnd, and SetClipper on the primary wrapper */
    hr = ((DDCreateClipperFn)VT(this->dd)[0x10 / 4])(this->dd, 0, &this->primaryClipper, NULL);
    if (hr != 0) {
        ReportError(hr, "CreateClipper1");
        return false;
    }
    hr = ((DDCreateClipperFn)VT(this->dd)[0x10 / 4])(this->dd, 0, &this->clipper2, NULL);
    if (hr != 0) {
        ReportError(hr, "CreateClipper2");
        return false;
    }
    hr = ((ClipSetHWndFn)VT(this->primaryClipper)[0x20 / 4])(this->primaryClipper, 0, RenderConfig().hwnd);
    if (hr != 0) {
        ReportError(hr, "AssignClipper1");
        return false;
    }
    hr = ((WrapCallFn)VT(this->primarySurface)[0x40 / 4])(this->primarySurface, (uint32_t)this->primaryClipper);
    if (hr != 0) {
        ReportError(hr, "SetClipper1");
        return false;
    }

    GFX_TRACE("GFX ENGINE: Common init ok.");
    /* the vtables of the engine's objects, as the original stores them at the end of the common init */
    G_U32(0x18C76738) = 0x18C74C5C;
    G_U32(0x18C76318) = 0x18C3A028;
    return true;
}

/* the thiscall entry the hook installs at 0x18C0C5C0 (ret 0) */
bool CC_THISCALL S4R_GfxDevice_InitCommon(GfxDevice *self)
{
    return self->InitCommon();
}
} /* namespace engine::gfxengine */

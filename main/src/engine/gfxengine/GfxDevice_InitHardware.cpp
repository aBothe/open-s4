/*
 * GfxDevice_InitHardware.cpp - 0x18C0DEA0 (rebuilt): the hardware (Direct3D) init of the render engine. Thiscall on the
 * device object in the original (no stack arguments, returns bool in al); here InitHardware(device).
 * Ported from ..\..\GfxEngine.dll (listing scratchpad an\18c0dea0.asm); the trace texts, the error names, the error
 * codes and the order of the side effects are the original's. C++ EH of the original is not reproduced.
 *
 * Helper conventions (read from the prologues and rets of each helper):
 *   0x18C0FC80 ReportError(hr, what)       cdecl; a bare ret in this DLL (no-op), the calls are kept
 *   0x18C31000 BBSupportTracePrintF        via GFX_TRACE (level 1)
 *   0x18C04390 NewSurface(bool)            cdecl
 *   0x18C2FF00 operator new(size)          cdecl (GfxNew)
 *   0x18C27D30 ()                          thiscall, no args, ecx = 0x18C76B98
 *   0x18C2BA60 (count)                     thiscall, 1 arg, ret 4 (called on GfxDevice::Current())
 *   0x18C27780 (size)                      thiscall, 1 arg, ret 4 (ecx = device)
 *   0x18C0DE80 () -> uint32                thiscall, no args, ret (ecx = device)
 *   0x18C0C310 ()                          no args, no ecx: a plain ret (cdecl with no args)
 *   0x18C04F00 ()                          thiscall, no args (ecx = 0x18C40ED8)
 *   0x18C03490 ()                          thiscall, no args (ecx = the DDSURFACEDESC2 buffer, 0xE8 bytes): zeroes it,
 *                                          sets dwSize 0x7C and ddpf.dwSize 0x20; returns the buffer
 *   0x18C034D0 (p1, p2, p3)                thiscall (ecx = the new object), ret 0xC: this[0] = p2, this[4] = p1,
 *                                          this[8] = p3
 *   0x18C22D10 (index, d0, d1, d2, mode)   thiscall (ecx = 0x18C737E0), ret 0x14
 *   Wrapper (GfxSurface) slot 0x2C Create  thiscall, 10 args, ret 0x28; a8 and a10 are read as bytes
 *   Wrapper slot 0x44 (0x18C04BB0)         thiscall, no args, plain ret: returns the wrapped surface (+0x08)
 *   IDirect3D7::CreateDevice (slot 4)      stdcall; the original pushes its device out-pointer (esi+0x14/+0x18)
 *                                          before the slot 0x44 call, which does not pop it: it is the 4th argument
 *   IDirectDraw7 on surface34: QueryInterface (slot 0), CreateSurface (slot 6, 0x18), GetAvailableVidMem (slot 23, 0x5C)
 *   IDirect3DDevice7: SetViewport (13), SetRenderState (20), SetTexture (35); SetTextureStageState (37, 0x94) by slot
 *
 * Names: the device fields +0x10 (the IDirect3D7), +0x14 (the landscape device) and +0x18 (the object device) are
 * accessed by offset: GfxDevice.hpp names +0x10 and +0x14 as surface10 and surface14 for other functions, which is
 * not what this function stores there.
 */
#include "s4.h"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDevice_InitHardware.hpp"
#include "engine/directx/IDirect3D7.hpp"
#include "engine/directx/IDirect3DDevice7.hpp"
#include "engine/directx/D3DViewport7.hpp"

namespace engine::gfxengine {

namespace {

#define G_U8(addr) GAME_VAR(uint8_t, addr)
#define G_U32(addr) GAME_VAR(uint32_t, addr)
#define G_I32(addr) GAME_VAR(int32_t, addr)

/* a string or a constant of GfxEngine.dll, by its original address */
#define STR_AT(addr) ((const char *)(uintptr_t)(addr))
#define DATA_AT(addr) ((const void *)(uintptr_t)(addr))

/* the helper calls of GfxEngine.dll (calling conventions in the header comment above) */
typedef void(CC_THISCALL *InitVoidFn)(void *self);                                     /* 0x18C27D30, 0x18C04F00, 0x18C03490 */
typedef uint32_t(CC_THISCALL *DeviceValueFn)(void *self);                              /* 0x18C0DE80 */
typedef void(CC_THISCALL *ResetObjectsFn)(void *self, uint32_t count);                 /* 0x18C2BA60 */
typedef void(CC_THISCALL *SetCacheSizeFn)(void *self, uint32_t size);                  /* 0x18C27780 */
typedef void(CC_THISCALL *CacheInitFn)(void *self, void *p1, void *p2, void *p3);      /* 0x18C034D0 */
typedef void(CC_THISCALL *TableSetupFn)(void *self, uint32_t index, uint32_t d0, uint32_t d1, uint32_t d2,
                                        uint32_t mode);                                /* 0x18C22D10 */
typedef void(CC_CDECL *PlainFn)(void);                                                 /* 0x18C0C310 */

/* the wrapper calls (thiscall): Create (slot 0x2C) and the wrapped surface (slot 0x44) */
typedef uint32_t(CC_THISCALL *WrapCreateFn)(void *self, void *target, uint32_t w, uint32_t h, uint32_t a4, uint32_t a5,
                                            uint32_t a6, uint32_t a7, uint32_t a8, uint32_t a9, uint32_t a10);
typedef void *(CC_THISCALL *WrapInnerFn)(void *self);

/* the COM methods that the headers do not declare (stdcall, the object first) */
typedef uint32_t(CC_STDCALL *QueryInterfaceFn)(void *self, const void *riid, void **ppv);          /* slot 0 */
typedef uint32_t(CC_STDCALL *DDCreateSurfaceFn)(void *self, void *desc, void **surface, void *outer); /* slot 6 (0x18) */
typedef uint32_t(CC_STDCALL *DDAvailVidMemFn)(void *self, void *caps, uint32_t *total, uint32_t *freeMem); /* slot 23 (0x5C) */
typedef uint32_t(CC_STDCALL *D3DSetTextureStageStateFn)(void *self, uint32_t stage, uint32_t state, uint32_t value); /* slot 37 (0x94) */

inline void **VT(void *obj) { return *(void ***)obj; }

/* a field of the device at an offset that this function uses (see the file comment) */
template <typename T>
inline T &At(void *base, uint32_t offset) { return *reinterpret_cast<T *>(reinterpret_cast<uint8_t *>(base) + offset); }

/* the render configuration bytes of the original: fullscreen (0x18C38FC9), isNT4 (0x18C38FCB), the flags (0x18C38FCC) */
inline uint32_t FullscreenByte() { return RenderConfig().fullscreen ? 1u : 0u; }
inline bool IsNT4() { return RenderConfig().isNT4; }
/* the colour class (0x18C39024): 1 when the mode is 1 */
inline uint32_t ModeIsOne() { return G_U32(0x18C39024) == 1 ? 1u : 0u; }
/* the create target: the DirectDraw object for NT4, else the render target at +0x34 */
inline void *Target(GfxDevice *d) { return IsNT4() ? (void *)d->dd : (void *)d->surface34; }
/* the flag 0x18C3907A (hardware object rendering): the object textures, the object managers and the cache */
inline bool HwObjectRendering() { return G_U8(0x18C3907A) != 0; }
/* the wrapped surface of a wrapper (slot 0x44, no stack arguments) */
inline void *InnerOf(void *wrapper) { return ((WrapInnerFn)VT(wrapper)[0x44 / 4])(wrapper); }
/* the 32-bit value of a COM result */
inline uint32_t Hr(long value) { return static_cast<uint32_t>(value); }

} /* namespace */

/* 0x18C0DEA0: the hardware init. */
bool InitHardware(GfxDevice *device)
{
    GFX_TRACE(STR_AT(0x18C39760)); /* "GFX ENGINE: Begin hardware init." */
    if (device->initFlag6F5 != 0 || device->initFlag6F4 != 0) {
        GFX_TRACE(STR_AT(0x18C39414)); /* "GFX ENGINE: INIT HARDWARE: Engine is already initialized!" */
        return true;
    }

    ((InitVoidFn)0x18C27D30)((void *)0x18C76B98);

    /* the IDirect3D7 object: QueryInterface on the render target (surface34), kept at +0x10 */
    uint32_t hr = ((QueryInterfaceFn)VT(device->surface34)[0])(device->surface34, DATA_AT(0x18C353D8),
                                                                &At<void *>(device, 0x10));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C383C0)); /* "QueryD3DInterface" */
        return false;
    }

    /* the cache size (edi): 0x80 when the flag at +0x719 is clear and the landscape HW bit is set, else 0x100 */
    ResetObjectsFn resetObjects = (ResetObjectsFn)0x18C2BA60;
    resetObjects(GfxDevice::Current(), 0x100);
    uint32_t cacheSize = 0x100u;
    if (GfxDevice::Current()->flag719 == 0 && LandscapeHwBit() != 0)
        cacheSize = 0x80u;
    ((SetCacheSizeFn)0x18C27780)(device, cacheSize);

    /* 44 landscape texture surfaces at +0x48: wrapper, colour target, Create (the size twice, 1, 1, 1, mode, 0, 0, fullscreen) */
    for (uint32_t i = 0; i < 44; i++) {
        GfxSurface *surface = NewSurface(IsNT4());
        At<GfxSurface *>(device, 0x48 + 4 * i) = surface;
        if (surface == NULL) {
            GFX_TRACE(STR_AT(0x18C38388)); /* "GFX ENGINE: Not enough memory to create surface object!" */
            return false;
        }
        hr = ((WrapCreateFn)VT(surface)[0x2C / 4])(surface, Target(device), cacheSize, cacheSize, 1, 1, 1, ModeIsOne(), 0, 0,
                                                    FullscreenByte());
        if (hr != 0) {
            ReportError(hr, STR_AT(0x18C39740)); /* "CreateLandscapeTextureSurface" */
            return false;
        }
    }

    if (HwObjectRendering()) {
        /* two object texture surfaces at +0xF8 (512 x 512) */
        for (uint32_t i = 0; i < 2; i++) {
            GfxSurface *surface = NewSurface(IsNT4());
            At<GfxSurface *>(device, 0xF8 + 4 * i) = surface;
            if (surface == NULL) {
                GFX_TRACE(STR_AT(0x18C38388));
                return false;
            }
            hr = ((WrapCreateFn)VT(surface)[0x2C / 4])(surface, Target(device), 0x200, 0x200, 1, 0, 1, 2, 0, 0, FullscreenByte());
            if (hr != 0) {
                ReportError(hr, STR_AT(0x18C39724)); /* "CreateObjectTextureSurface" */
                return false;
            }
        }
        /* two more object texture surfaces at +0x100 (512 x 512) */
        for (uint32_t i = 0; i < 2; i++) {
            GfxSurface *surface = NewSurface(IsNT4());
            At<GfxSurface *>(device, 0x100 + 4 * i) = surface;
            if (surface == NULL) {
                GFX_TRACE(STR_AT(0x18C38388));
                return false;
            }
            hr = ((WrapCreateFn)VT(surface)[0x2C / 4])(surface, Target(device), 0x200, 0x200, 0, 0, 1, 2, 0, 0, FullscreenByte());
            if (hr != 0) {
                ReportError(hr, STR_AT(0x18C396E8)); /* "CreateObjectTextureSystemMemory" */
                return false;
            }
        }
    }

    /* the landscape render device: CreateDevice(IID_IDirect3DHALDevice, the landscape surface's wrapped surface,
     * &device at +0x14); the device pointer is the 4th argument, pushed before the slot 0x44 call */
    engine::directx::IDirect3D7 *d3d = At<engine::directx::IDirect3D7 *>(device, 0x10);
    void *inner = InnerOf(device->landscapeSurface);
    hr = Hr(d3d->CreateDevice(DATA_AT(0x18C353A8), inner, &At<void *>(device, 0x14)));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C39708)); /* "CreateLandscapeRenderDevice" */
        return false;
    }

    /* the object render device at +0x18 (from the final render surface) */
    inner = InnerOf(device->finalRenderSurface);
    hr = Hr(d3d->CreateDevice(DATA_AT(0x18C353A8), inner, &At<void *>(device, 0x18)));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C396CC)); /* "CreateObjectRenderDevice" */
        return false;
    }

    /* the viewport at +0x1C: (0, 0, width, height, 0.0, 1.0), set on both devices */
    engine::directx::D3DViewport7 &viewport = At<engine::directx::D3DViewport7>(device, 0x1C);
    viewport.x = 0;
    viewport.y = 0;
    viewport.width = static_cast<uint32_t>(RenderConfig().width);
    viewport.height = static_cast<uint32_t>(RenderConfig().height);
    viewport.minZ = 0.0f;
    viewport.maxZ = 1.0f;

    engine::directx::IDirect3DDevice7 *landDev = At<engine::directx::IDirect3DDevice7 *>(device, 0x14);
    hr = Hr(landDev->SetViewport(&viewport));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C396B4)); /* "SetLandscapeViewport" */
        return false;
    }
    engine::directx::IDirect3DDevice7 *objDev = At<engine::directx::IDirect3DDevice7 *>(device, 0x18);
    hr = Hr(objDev->SetViewport(&viewport));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C396A0)); /* "SetObjectViewport" */
        return false;
    }

    /* the first landscape texture (+0x48) as the texture of stage 0 */
    void *texture = InnerOf(At<GfxSurface *>(device, 0x48));
    hr = Hr(landDev->SetTexture(0, texture));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C39684)); /* "SetDefaultLandscapeTexture" */
        return false;
    }

    hr = Hr(landDev->SetRenderState(0x16 /* D3DRENDERSTATE_CULLMODE */, 1));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C39678)); /* "SetCulling" */
        return false;
    }
    hr = Hr(landDev->SetRenderState(4 /* D3DRENDERSTATE_TEXTUREPERSPECTIVE */, 0));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C39660)); /* "SetTextureCorrecture" */
        return false;
    }
    hr = Hr(landDev->SetRenderState(7 /* D3DRENDERSTATE_ZENABLE */, 0));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C39650)); /* "DisableZBuffer" */
        return false;
    }
    hr = Hr(landDev->SetRenderState(0x8E, 0));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C3963C)); /* "DisableCameraView" */
        return false;
    }
    /* SetTextureStageState(stage 0, D3DTSS_ADDRESS = 12, D3DTADDRESS_WRAP = 1) */
    hr = Hr(((D3DSetTextureStageStateFn)VT(landDev)[0x94 / 4])(landDev, 0, 0xC, 1));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C39624)); /* "SetTextureAdressMode" */
        return false;
    }
    hr = Hr(landDev->SetRenderState(9 /* D3DRENDERSTATE_SHADEMODE */, 2 /* D3DSHADE_GOURAUD */));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C39610)); /* "SetLandscapeShading" */
        return false;
    }
    hr = Hr(landDev->SetRenderState(0x1D /* D3DRENDERSTATE_LIGHTING */, 1));
    if (hr != 0) {
        ReportError(hr, STR_AT(0x18C395F8)); /* "SetLandscapeLighting" */
        return false;
    }

    if (HwObjectRendering()) {
        /* the object side (the object textures and render states) */
        PlainFn clear = (PlainFn)0x18C0C310;
        clear();

        void *objectTexture = InnerOf(At<GfxSurface *>(device, 0xF8));
        hr = Hr(objDev->SetTexture(0, objectTexture));
        if (hr != 0) {
            ReportError(hr, STR_AT(0x18C395E0)); /* "SetDefaultObjectTexture" */
            return false;
        }
        hr = Hr(objDev->SetRenderState(9, 1 /* D3DSHADE_FLAT */));
        if (hr != 0) {
            ReportError(hr, STR_AT(0x18C395CC)); /* "SetObjectShading" */
            return false;
        }
        hr = Hr(objDev->SetRenderState(0x1D, 0));
        if (hr != 0) {
            ReportError(hr, STR_AT(0x18C395B8)); /* "SetObjectLighting" */
            return false;
        }
        hr = Hr(objDev->SetRenderState(0x1B /* D3DRENDERSTATE_ALPHABLENDENABLE */, 1));
        if (hr != 0) {
            ReportError(hr, STR_AT(0x18C395A4)); /* "EnableAlphaBlending" */
            return false;
        }
        hr = Hr(objDev->SetRenderState(0x13 /* D3DRENDERSTATE_SRCBLEND */, 5 /* D3DBLEND_SRCALPHA */));
        if (hr != 0) {
            ReportError(hr, STR_AT(0x18C39594)); /* "SetSourceBlend" */
            return false;
        }
        hr = Hr(objDev->SetRenderState(0x14 /* D3DRENDERSTATE_DESTBLEND */, 6 /* D3DBLEND_INVSRCALPHA */));
        if (hr != 0) {
            ReportError(hr, STR_AT(0x18C39584)); /* "SetDestBlend" */
            return false;
        }
        /* the filter: 2 (linear) when the flag bit 8 of the render flags is set, else 1 (point); MAG then MIN */
        uint32_t filter = (RenderConfig().flags & GFX_CFG_FILTERING) != 0 ? 2u : 1u;
        hr = Hr(((D3DSetTextureStageStateFn)VT(objDev)[0x94 / 4])(objDev, 0, 0x10 /* D3DTSS_MAGFILTER */, filter));
        if (hr != 0) {
            ReportError(hr, STR_AT(0x18C39570)); /* "SetObjectFiltering" */
            return false;
        }
        hr = Hr(((D3DSetTextureStageStateFn)VT(objDev)[0x94 / 4])(objDev, 0, 0x11 /* D3DTSS_MINFILTER */, filter));
        if (hr != 0) {
            ReportError(hr, STR_AT(0x18C39570)); /* "SetObjectFiltering" */
            return false;
        }

        ((InitVoidFn)0x18C04F00)((void *)0x18C40ED8);
        for (uint32_t i = 0; i < 8; i++) {
            uint32_t d0 = G_U32(0x18C739EC + 12 * i);
            uint32_t d1 = G_U32(0x18C739EC + 12 * i + 4);
            uint32_t d2 = G_U32(0x18C739EC + 12 * i + 8);
            ((TableSetupFn)0x18C22D10)((void *)0x18C737E0, i, d0, d1, d2, 2);
        }
        G_U32(0x18C7673C) = 0x18C08C50;
        G_U32(0x18C76740) = 0x18C09F30;
        G_U32(0x18C76744) = 0x18C0A3E0;
        G_U32(0x18C76748) = 0x18C09230;
        G_U32(0x18C7674C) = 0x18C0A2C0;
        G_U32(0x18C76750) = 0x18C0AB30;
        G_U32(0x18C76754) = 0x18C09110;
    } else {
        /* the same table calls with the mode value of 0x18C0DE80 as the last argument */
        for (uint32_t i = 0; i < 8; i++) {
            uint32_t d0 = G_U32(0x18C739EC + 12 * i);
            uint32_t d1 = G_U32(0x18C739EC + 12 * i + 4);
            uint32_t d2 = G_U32(0x18C739EC + 12 * i + 8);
            uint32_t mode = ((DeviceValueFn)0x18C0DE80)(device);
            ((TableSetupFn)0x18C22D10)((void *)0x18C737E0, i, d0, d1, d2, mode);
        }
        G_U32(0x18C7673C) = 0x18C160A0;
        G_U32(0x18C76740) = 0x18C1D060;
        G_U32(0x18C76744) = 0x18C1EF70;
        G_U32(0x18C76748) = 0x18C17350;
        G_U32(0x18C7674C) = 0x18C1E790;
        G_U32(0x18C76750) = 0x18C22550;
        G_U32(0x18C76754) = 0x18C16B70;
    }

    if (HwObjectRendering()) {
        /* the two object managers (0x9A4 bytes each) at +0x6FC: the ctor takes the wrapped surfaces of +0xF8 and +0x100
         * and the object device; the pointer is stored before the NULL check (as the original does) */
        for (uint32_t i = 0; i < 2; i++) {
            void *manager = GfxNew(0x9A4);
            if (manager != NULL) {
                void *second = InnerOf(At<GfxSurface *>(device, 0x100 + 4 * i));
                void *first = InnerOf(At<GfxSurface *>(device, 0xF8 + 4 * i));
                ((CacheInitFn)0x18C034D0)(manager, first, second, objDev);
            }
            At<void *>(device, 0x6FC + 4 * i) = manager;
            if (manager == NULL) {
                GFX_TRACE(STR_AT(0x18C39530)); /* "GFX ENGINE: No memory to create PictureManager" */
                return false;
            }
        }

        /* the video memory for the cache surfaces (the cache size of the DirectDraw object at +0x34) */
        G_U32(0x18C407A0) = G_U32(0x18C39060);
        uint32_t caps[4] = {0x1000u, 0u, 0u, 0u};
        uint32_t total = 0;
        uint32_t freeMem = 0;
        void *renderTarget = device->surface34;
        hr = Hr(((DDAvailVidMemFn)VT(renderTarget)[0x5C / 4])(renderTarget, caps, &total, &freeMem));
        if (hr != 0) {
            ReportError(hr, STR_AT(0x18C39560)); /* "GetVideoMemory" */
            return false;
        }
        GFX_TRACE(STR_AT(0x18C39500), freeMem); /* "GFX ENGINE: Available vid mem for cache is %d" */

        /* the cache surfaces are made only when the free memory is above 0x118C30 (signed test); the count is zero
         * until then */
        At<uint32_t>(device, 0x420) = 0;
        if (static_cast<int32_t>(freeMem - 0x118C30u) > 0) {
            /* DDSURFACEDESC2 (0x7C bytes; the helper also writes the 0x6C bytes after it): 512-like 0x200 square,
             * the pixel format ARGB4444 (flags 0x41, 16 bits, masks 0xF00 / 0xF0 / 0xF / 0xF000), caps 0x5000 */
            uint32_t desc[0x3A];
            ((InitVoidFn)0x18C03490)(desc);
            desc[0x04 / 4] = 0x1007;   /* dwFlags: DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT */
            desc[0x08 / 4] = 0x200;    /* dwHeight */
            desc[0x0C / 4] = 0x200;    /* dwWidth */
            desc[0x4C / 4] = 0x41;     /* ddpfPixelFormat.dwFlags */
            desc[0x50 / 4] = 0;        /* dwFourCC */
            desc[0x54 / 4] = 0x10;     /* dwRGBBitCount */
            desc[0x58 / 4] = 0xF00;    /* dwRBitMask */
            desc[0x5C / 4] = 0xF0;     /* dwGBitMask */
            desc[0x60 / 4] = 0xF;      /* dwBBitMask */
            desc[0x64 / 4] = 0xF000;   /* dwRGBAlphaBitMask */
            desc[0x68 / 4] = 0x5000;   /* ddsCaps.dwCaps */

            /* the count starts at 1 when the free memory differs from 0x198C30 (the original's unsigned "> 0" test) */
            uint32_t more = (freeMem - 0x198C30u) != 0 ? 1u : 0u;
            At<uint32_t>(device, 0x420) = more;
            if (more != 0) {
                for (;;) {
                    uint32_t count = At<uint32_t>(device, 0x420);
                    if (static_cast<int32_t>(count) >= 0xB4)
                        break;
                    void *&cacheSurface = At<void *>(device, 0x150 + 4 * count);
                    hr = Hr(((DDCreateSurfaceFn)VT(renderTarget)[0x18 / 4])(renderTarget, desc, &cacheSurface, NULL));
                    if (hr != 0) {
                        if (hr == 0x8876017Cu) { /* DDERR_OUTOFVIDEOMEMORY: the cache is full */
                            GFX_TRACE(STR_AT(0x18C3949C), count); /* "%d cache surfaces created. Running out of video mem!" */
                            break;
                        }
                        ReportError(hr, STR_AT(0x18C39488)); /* "CreateCacheSurfaces" */
                        return false;
                    }
                    hr = Hr(((DDAvailVidMemFn)VT(renderTarget)[0x5C / 4])(renderTarget, caps, &total, &freeMem));
                    if (hr != 0) {
                        ReportError(hr, STR_AT(0x18C39560)); /* "GetVideoMemory" */
                        return false;
                    }
                    more = (freeMem - 0x198C30u) != 0 ? 1u : 0u;

                    void *cacheManager = GfxNew(0x824);
                    if (cacheManager != NULL)
                        ((CacheInitFn)0x18C034D0)(cacheManager, At<void *>(device, 0x150 + 4 * count), NULL, objDev);
                    At<void *>(device, 0x424 + 4 * count) = cacheManager;
                    count = At<uint32_t>(device, 0x420);
                    if (At<void *>(device, 0x424 + 4 * count) == NULL) {
                        GFX_TRACE(STR_AT(0x18C39450)); /* "GFX ENGINE: Out of memory while creating CacheManager" */
                        return false;
                    }
                    At<uint32_t>(device, 0x420) = count + 1;
                    if (more == 0)
                        break;
                }
            }
        }

        /* the object cache divisor and mask (signed division of the global at 0x18C38FF8 by 24, as the original does) */
        G_U32(0x18C3A030) = 0xFFFF0000u;
        G_U32(0x18C3A028) = static_cast<uint32_t>(G_I32(0x18C38FF8) / 24);
        if (At<void *>(GfxDevice::Current(), 0x6FC) != NULL)
            G_U32(0x18C407A0) = G_U32(0x18C39060);
    }

    GfxDevice::Current()->initFlag6F5 = 1;
    GFX_TRACE(STR_AT(0x18C394E0)); /* "GFX ENGINE: Hardware init ok." */
    return true;
}

} /* namespace engine::gfxengine */

/*
 * GfxDevice_InitHardware.cpp - 0x18C0DEA0 (rebuilt): the hardware (Direct3D) init of the render engine. Thiscall on the
 * device object in the original (no stack arguments, returns bool in al); here InitHardware(device), which runs
 * GfxHardwareInit.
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
 * Names: the device fields are those of GfxDeviceFields (GfxDevice.hpp names +0x10 and +0x14 surface10 and surface14 for
 * other functions, which is not what this function stores there).
 */
#include "engine/gfxengine/objectdraw/ObjectDrawSlot0.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot1.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot2.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot3.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot4.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot5.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawSlot6.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot0.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot1.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot2.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot3.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot4.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot5.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareSlot6.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include "s4.h"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxDevice_InitHardware.hpp"
#include "engine/gfxengine/GfxHardwareInit.hpp"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/GfxViewState.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/GfxPixelState.hpp"
#include "engine/gfxengine/GfxSurfaceCalls.hpp"
#include "engine/gfxengine/GfxSurfaceDescPair.hpp"
#include "engine/gfxengine/GfxTable40ED8.hpp"
#include "engine/gfxengine/LandscapeColourRamps.hpp"
#include "engine/directx/IDirect3D7.hpp"
#include "engine/directx/IDirect3DDevice7.hpp"

namespace engine::gfxengine {

namespace {

/* a string or a constant of GfxEngine.dll, by its original address */
#define DATA_AT(addr) ((const void *)(uintptr_t)(addr))

/* the helper calls of GfxEngine.dll (calling conventions in the header comment above) */
typedef uint32_t(CC_THISCALL *DeviceValueFn)(void *self);                              /* 0x18C0DE80 */
typedef void(CC_THISCALL *ResetObjectsFn)(void *self, uint32_t count);                 /* 0x18C2BA60 */
typedef void(CC_THISCALL *SetCacheSizeFn)(void *self, uint32_t size);                  /* 0x18C27780 */
typedef void(CC_THISCALL *TableSetupFn)(void *self, uint32_t index, uint32_t d0, uint32_t d1, uint32_t d2,
                                        uint32_t mode);                                /* 0x18C22D10 */
typedef void(CC_CDECL *PlainFn)(void);                                                 /* 0x18C0C310 */

/* the COM methods that the headers do not declare (stdcall, the object first) */
typedef uint32_t(CC_STDCALL *QueryInterfaceFn)(void *self, const void *riid, void **ppv);          /* slot 0 */
typedef uint32_t(CC_STDCALL *DDCreateSurfaceFn)(void *self, void *desc, void **surface, void *outer); /* slot 6 (0x18) */
typedef uint32_t(CC_STDCALL *DDAvailVidMemFn)(void *self, void *caps, uint32_t *total, uint32_t *freeMem); /* slot 23 (0x5C) */
typedef uint32_t(CC_STDCALL *D3DSetTextureStageStateFn)(void *self, uint32_t stage, uint32_t state, uint32_t value); /* slot 37 (0x94) */

inline void **VT(void *obj) { return *(void ***)obj; }

/* the render configuration bytes of the original: fullscreen (0x18C38FC9), isNT4 (0x18C38FCB), the flags (0x18C38FCC) */
inline uint32_t FullscreenByte() { return RenderConfig().fullscreen ? 1u : 0u; }
inline bool IsNT4() { return RenderConfig().isNT4; }
/* the create target: the DirectDraw object for NT4, else the render target at +0x34 */
inline void *Target(GfxDevice *d) { return IsNT4() ? (void *)d->dd : (void *)d->surface34; }
inline engine::directx::IDirect3DDevice7 *Device7(void *p) { return static_cast<engine::directx::IDirect3DDevice7 *>(p); }
/* the 32-bit value of a COM result */
inline uint32_t Hr(long value) { return static_cast<uint32_t>(value); }

} /* namespace */

/* 0x18C0DEA0: the hardware init. */
bool GfxHardwareInit::Run(GfxDevice *gfxDevice)
{
    GfxDeviceFields *device = GfxDeviceFields::Of(gfxDevice);
    GFX_TRACE("GFX ENGINE: Begin hardware init."); /* "GFX ENGINE: Begin hardware init." */
    if (device->initFlag6F5 != 0 || device->initFlag6F4 != 0) {
        GFX_TRACE("GFX ENGINE: INIT HARDWARE: Engine is already initialized!"); /* "GFX ENGINE: INIT HARDWARE: Engine is already initialized!" */
        return true;
    }

    LandscapeColourRamps::Instance()->Fill();

    /* the IDirect3D7 object: QueryInterface on the render target (surface34), kept at +0x10 */
    uint32_t hr = ((QueryInterfaceFn)VT(device->renderTarget)[0])(device->renderTarget, const_cast<uint8_t *>(constants::kIidDirect3D7),
                                                                  &device->d3d);
    if (hr != 0) {
        ReportError(hr, "QueryD3DInterface"); /* "QueryD3DInterface" */
        return false;
    }

    /* the cache size (edi): 0x80 when the flag at +0x719 is clear and the landscape HW bit is set, else 0x100 */
    ResetObjectsFn resetObjects = (ResetObjectsFn)0x18C2BA60;
    resetObjects(GfxDevice::Current(), 0x100);
    uint32_t cacheSize = 0x100u;
    if (GfxDevice::Current()->flag719 == 0 && LandscapeHwBit())
        cacheSize = 0x80u;
    ((SetCacheSizeFn)0x18C27780)(gfxDevice, cacheSize);

    if (!CreateLandscapeTextures(gfxDevice, cacheSize))
        return false;
    if (GfxHardwareState::ObjectHardware() && !CreateObjectTextures(gfxDevice))
        return false;
    if (!CreateRenderDevices(device) || !SetViewports(device) || !SetLandscapeStates(device))
        return false;
    if (GfxHardwareState::ObjectHardware() && !SetObjectStates(device))
        return false;
    SetupDrawTables(gfxDevice);

    if (GfxHardwareState::ObjectHardware()) {
        if (!CreatePictureManagers(device) || !CreateCacheSurfaces(device))
            return false;

        /* the object cache divisor and mask (signed division by 24, as the original does) */
        GfxHardwareState::CacheMask() = 0xFFFF0000u;
        GfxHardwareState::CacheDivisor() = static_cast<uint32_t>(MapViewGeometry::ViewWidth() / 24);
        if (GfxDeviceFields::Of(GfxDevice::Current())->pictureManagers[0] != NULL)
            CameraViewState::TriangleScaleCopy() = GfxViewState::TriangleScaleBits();
    }

    GfxDevice::Current()->initFlag6F5 = 1;
    GFX_TRACE("GFX ENGINE: Hardware init ok."); /* "GFX ENGINE: Hardware init ok." */
    return true;
}

bool GfxHardwareInit::CreateLandscapeTextures(GfxDevice *device, uint32_t size)
{
    uint32_t hr;
    /* 44 landscape texture surfaces at +0x48: wrapper, colour target, Create (the size twice, 1, 1, 1, mode, 0, 0, fullscreen) */
    for (uint32_t i = 0; i < GfxDeviceFields::kLandscapeTextureCount; i++) {
        GfxSurface *surface = NewSurface(IsNT4());
        GfxDeviceFields::Of(device)->landscapeTextures[i] = surface;
        if (surface == NULL) {
            GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!"); /* "GFX ENGINE: Not enough memory to create surface object!" */
            return false;
        }
        hr = GfxSurfaceCalls::Create(surface, Target(device), size, size, 1, 1, 1, GfxPixelState::IsClassOne(), 0, 0,
                                                    FullscreenByte());
        if (hr != 0) {
            ReportError(hr, "CreateLandscapeTextureSurface"); /* "CreateLandscapeTextureSurface" */
            return false;
        }
    }
    return true;
}

bool GfxHardwareInit::CreateObjectTextures(GfxDevice *device)
{
    uint32_t hr;
    /* two object texture surfaces at +0xF8 (512 x 512) */
    for (uint32_t i = 0; i < 2; i++) {
        GfxSurface *surface = NewSurface(IsNT4());
        GfxDeviceFields::Of(device)->objectTextures[i] = surface;
        if (surface == NULL) {
            GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
            return false;
        }
        hr = GfxSurfaceCalls::Create(surface, Target(device), 0x200, 0x200, 1, 0, 1, 2, 0, 0, FullscreenByte());
        if (hr != 0) {
            ReportError(hr, "CreateObjectTextureSurface"); /* "CreateObjectTextureSurface" */
            return false;
        }
    }
    /* two more object texture surfaces at +0x100 (512 x 512) */
    for (uint32_t i = 0; i < 2; i++) {
        GfxSurface *surface = NewSurface(IsNT4());
        GfxDeviceFields::Of(device)->objectTexturesSystem[i] = surface;
        if (surface == NULL) {
            GFX_TRACE("GFX ENGINE: Not enough memory to create surface object!");
            return false;
        }
        hr = GfxSurfaceCalls::Create(surface, Target(device), 0x200, 0x200, 0, 0, 1, 2, 0, 0, FullscreenByte());
        if (hr != 0) {
            ReportError(hr, "CreateObjectTextureSystemMemory"); /* "CreateObjectTextureSystemMemory" */
            return false;
        }
    }
    return true;
}

bool GfxHardwareInit::CreateRenderDevices(GfxDeviceFields *device)
{
    /* the landscape render device: CreateDevice(IID_IDirect3DHALDevice, the landscape surface's wrapped surface,
     * &device at +0x14); the device pointer is the 4th argument, pushed before the slot 0x44 call */
    engine::directx::IDirect3D7 *d3d = static_cast<engine::directx::IDirect3D7 *>(device->d3d);
    void *inner = GfxSurfaceCalls::Inner(device->landscapeSurface);
    uint32_t hr = Hr(d3d->CreateDevice(const_cast<uint8_t *>(constants::kIidHardwareDevice), inner, &device->landscapeDevice));
    if (hr != 0) {
        ReportError(hr, "CreateLandscapeRenderDevice"); /* "CreateLandscapeRenderDevice" */
        return false;
    }

    /* the object render device at +0x18 (from the final render surface) */
    inner = GfxSurfaceCalls::Inner(device->finalRenderSurface);
    hr = Hr(d3d->CreateDevice(const_cast<uint8_t *>(constants::kIidHardwareDevice), inner, &device->objectDevice));
    if (hr != 0) {
        ReportError(hr, "CreateObjectRenderDevice"); /* "CreateObjectRenderDevice" */
        return false;
    }
    return true;
}

bool GfxHardwareInit::SetViewports(GfxDeviceFields *device)
{
    uint32_t hr;
    /* the viewport at +0x1C: (0, 0, width, height, 0.0, 1.0), set on both devices */
    engine::directx::D3DViewport7 &viewport = device->viewport;
    viewport.x = 0;
    viewport.y = 0;
    viewport.width = static_cast<uint32_t>(RenderConfig().width);
    viewport.height = static_cast<uint32_t>(RenderConfig().height);
    viewport.minZ = 0.0f;
    viewport.maxZ = 1.0f;

    engine::directx::IDirect3DDevice7 *landDev = Device7(device->landscapeDevice);
    hr = Hr(landDev->SetViewport(&viewport));
    if (hr != 0) {
        ReportError(hr, "SetLandscapeViewport"); /* "SetLandscapeViewport" */
        return false;
    }
    engine::directx::IDirect3DDevice7 *objDev = Device7(device->objectDevice);
    hr = Hr(objDev->SetViewport(&viewport));
    if (hr != 0) {
        ReportError(hr, "SetObjectViewport"); /* "SetObjectViewport" */
        return false;
    }
    return true;
}

bool GfxHardwareInit::SetLandscapeStates(GfxDeviceFields *device)
{
    uint32_t hr;
    engine::directx::IDirect3DDevice7 *landDev = Device7(device->landscapeDevice);
    /* the first landscape texture (+0x48) as the texture of stage 0 */
    void *texture = GfxSurfaceCalls::Inner(device->landscapeTextures[0]);
    hr = Hr(landDev->SetTexture(0, texture));
    if (hr != 0) {
        ReportError(hr, "SetDefaultLandscapeTexture"); /* "SetDefaultLandscapeTexture" */
        return false;
    }

    hr = Hr(landDev->SetRenderState(0x16 /* D3DRENDERSTATE_CULLMODE */, 1));
    if (hr != 0) {
        ReportError(hr, "SetCulling"); /* "SetCulling" */
        return false;
    }
    hr = Hr(landDev->SetRenderState(4 /* D3DRENDERSTATE_TEXTUREPERSPECTIVE */, 0));
    if (hr != 0) {
        ReportError(hr, "SetTextureCorrecture"); /* "SetTextureCorrecture" */
        return false;
    }
    hr = Hr(landDev->SetRenderState(7 /* D3DRENDERSTATE_ZENABLE */, 0));
    if (hr != 0) {
        ReportError(hr, "DisableZBuffer"); /* "DisableZBuffer" */
        return false;
    }
    hr = Hr(landDev->SetRenderState(0x8E, 0));
    if (hr != 0) {
        ReportError(hr, "DisableCameraView"); /* "DisableCameraView" */
        return false;
    }
    /* SetTextureStageState(stage 0, D3DTSS_ADDRESS = 12, D3DTADDRESS_WRAP = 1) */
    hr = Hr(((D3DSetTextureStageStateFn)VT(landDev)[0x94 / 4])(landDev, 0, 0xC, 1));
    if (hr != 0) {
        ReportError(hr, "SetTextureAdressMode"); /* "SetTextureAdressMode" */
        return false;
    }
    hr = Hr(landDev->SetRenderState(9 /* D3DRENDERSTATE_SHADEMODE */, 2 /* D3DSHADE_GOURAUD */));
    if (hr != 0) {
        ReportError(hr, "SetLandscapeShading"); /* "SetLandscapeShading" */
        return false;
    }
    hr = Hr(landDev->SetRenderState(0x1D /* D3DRENDERSTATE_LIGHTING */, 1));
    if (hr != 0) {
        ReportError(hr, "SetLandscapeLighting"); /* "SetLandscapeLighting" */
        return false;
    }
    return true;
}

bool GfxHardwareInit::SetObjectStates(GfxDeviceFields *device)
{
    uint32_t hr;
    engine::directx::IDirect3DDevice7 *objDev = Device7(device->objectDevice);
    /* the object side (the object textures and render states) */
    PlainFn clear = (PlainFn)0x18C0C310;
    clear();

    void *objectTexture = GfxSurfaceCalls::Inner(device->objectTextures[0]);
    hr = Hr(objDev->SetTexture(0, objectTexture));
    if (hr != 0) {
        ReportError(hr, "SetDefaultObjectTexture"); /* "SetDefaultObjectTexture" */
        return false;
    }
    hr = Hr(objDev->SetRenderState(9, 1 /* D3DSHADE_FLAT */));
    if (hr != 0) {
        ReportError(hr, "SetObjectShading"); /* "SetObjectShading" */
        return false;
    }
    hr = Hr(objDev->SetRenderState(0x1D, 0));
    if (hr != 0) {
        ReportError(hr, "SetObjectLighting"); /* "SetObjectLighting" */
        return false;
    }
    hr = Hr(objDev->SetRenderState(0x1B /* D3DRENDERSTATE_ALPHABLENDENABLE */, 1));
    if (hr != 0) {
        ReportError(hr, "EnableAlphaBlending"); /* "EnableAlphaBlending" */
        return false;
    }
    hr = Hr(objDev->SetRenderState(0x13 /* D3DRENDERSTATE_SRCBLEND */, 5 /* D3DBLEND_SRCALPHA */));
    if (hr != 0) {
        ReportError(hr, "SetSourceBlend"); /* "SetSourceBlend" */
        return false;
    }
    hr = Hr(objDev->SetRenderState(0x14 /* D3DRENDERSTATE_DESTBLEND */, 6 /* D3DBLEND_INVSRCALPHA */));
    if (hr != 0) {
        ReportError(hr, "SetDestBlend"); /* "SetDestBlend" */
        return false;
    }
    /* the filter: 2 (linear) when the flag bit 8 of the render flags is set, else 1 (point); MAG then MIN */
    uint32_t filter = RenderConfig().Has(engine::GfxConfigFlags::Filtering) ? 2u : 1u;
    hr = Hr(((D3DSetTextureStageStateFn)VT(objDev)[0x94 / 4])(objDev, 0, 0x10 /* D3DTSS_MAGFILTER */, filter));
    if (hr != 0) {
        ReportError(hr, "SetObjectFiltering"); /* "SetObjectFiltering" */
        return false;
    }
    hr = Hr(((D3DSetTextureStageStateFn)VT(objDev)[0x94 / 4])(objDev, 0, 0x11 /* D3DTSS_MINFILTER */, filter));
    if (hr != 0) {
        ReportError(hr, "SetObjectFiltering"); /* "SetObjectFiltering" */
        return false;
    }
    return true;
}

/* the table calls (0x18C22D10) and the seven object draw routines, by hardware or software object drawing */
void GfxHardwareInit::SetupDrawTables(GfxDevice *device)
{
    if (GfxHardwareState::ObjectHardware()) {
        GfxTable40ED8::Instance()->Clear();
        for (uint32_t i = 0; i < 8; i++) {
            const uint32_t *triple = GfxHardwareState::TableTriple(i);
            ((TableSetupFn)0x18C22D10)((void *)GFX_ADDR(S4R_playerColours), i, triple[0], triple[1], triple[2], 2);
        }
        GfxHardwareState::ObjectProcs()[0] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawHardwareSlot0::Run);
        GfxHardwareState::ObjectProcs()[1] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawHardwareSlot1::Run);
        GfxHardwareState::ObjectProcs()[2] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawHardwareSlot2::Run);
        GfxHardwareState::ObjectProcs()[3] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawHardwareSlot3::Run);
        GfxHardwareState::ObjectProcs()[4] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawHardwareSlot4::Run);
        GfxHardwareState::ObjectProcs()[5] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawHardwareSlot5::Run);
        GfxHardwareState::ObjectProcs()[6] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawHardwareSlot6::Run);
    } else {
        /* the same table calls with the mode value of 0x18C0DE80 as the last argument */
        for (uint32_t i = 0; i < 8; i++) {
            const uint32_t *triple = GfxHardwareState::TableTriple(i);
            uint32_t mode = ((DeviceValueFn)0x18C0DE80)(device);
            ((TableSetupFn)0x18C22D10)((void *)GFX_ADDR(S4R_playerColours), i, triple[0], triple[1], triple[2], mode);
        }
        GfxHardwareState::ObjectProcs()[0] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawSlot0::Run);
        GfxHardwareState::ObjectProcs()[1] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawSlot1::Run);
        GfxHardwareState::ObjectProcs()[2] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawSlot2::Run);
        GfxHardwareState::ObjectProcs()[3] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawSlot3::Run);
        GfxHardwareState::ObjectProcs()[4] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawSlot4::Run);
        GfxHardwareState::ObjectProcs()[5] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawSlot5::Run);
        GfxHardwareState::ObjectProcs()[6] = reinterpret_cast<uint32_t>(&objectdraw::ObjectDrawSlot6::Run);
    }
}

bool GfxHardwareInit::CreatePictureManagers(GfxDeviceFields *device)
{
    /* the two object managers (0x9A4 bytes each) at +0x6FC: the ctor takes the wrapped surfaces of +0xF8 and +0x100
     * and the object device; the pointer is stored before the NULL check (as the original does) */
    for (uint32_t i = 0; i < 2; i++) {
        void *manager = GfxRuntime::New(0x9A4);
        if (manager != NULL) {
            void *second = GfxSurfaceCalls::Inner(device->objectTexturesSystem[i]);
            void *first = GfxSurfaceCalls::Inner(device->objectTextures[i]);
            static_cast<GfxCacheManager *>(manager)->Construct(first, second, device->objectDevice);
        }
        device->pictureManagers[i] = manager;
        if (manager == NULL) {
            GFX_TRACE("GFX ENGINE: No memory to create PictureManager"); /* "GFX ENGINE: No memory to create PictureManager" */
            return false;
        }
    }
    return true;
}

bool GfxHardwareInit::CreateCacheSurfaces(GfxDeviceFields *device)
{
    uint32_t hr;
    /* the video memory for the cache surfaces (the cache size of the DirectDraw object at +0x34) */
    CameraViewState::TriangleScaleCopy() = GfxViewState::TriangleScaleBits();
    uint32_t caps[4] = {0x1000u, 0u, 0u, 0u};
    uint32_t total = 0;
    uint32_t freeMem = 0;
    void *renderTarget = device->renderTarget;
    hr = Hr(((DDAvailVidMemFn)VT(renderTarget)[0x5C / 4])(renderTarget, caps, &total, &freeMem));
    if (hr != 0) {
        ReportError(hr, "GetVideoMemory"); /* "GetVideoMemory" */
        return false;
    }
    GFX_TRACE("GFX ENGINE: Available vid mem for cache is %d", freeMem); /* "GFX ENGINE: Available vid mem for cache is %d" */

    /* the cache surfaces are made only when the free memory is above 0x118C30 (signed test); the count is zero
     * until then */
    device->cacheCount = 0;
    if (static_cast<int32_t>(freeMem - 0x118C30u) > 0) {
        /* DDSURFACEDESC2 (0x7C bytes; the helper also writes the 0x6C bytes after it): 512-like 0x200 square,
         * the pixel format ARGB4444 (flags 0x41, 16 bits, masks 0xF00 / 0xF0 / 0xF / 0xF000), caps 0x5000 */
        GfxSurfaceDescPair desc;
        desc.Construct();
        desc.desc7.flags = 0x1007;   /* dwFlags: DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT */
        desc.desc7.height = 0x200;    /* dwHeight */
        desc.desc7.width = 0x200;    /* dwWidth */
        desc.desc7.formatFlags = 0x41;     /* ddpfPixelFormat.dwFlags */
        desc.desc7.fourCC = 0;        /* dwFourCC */
        desc.desc7.bitCount = 0x10;     /* dwRGBBitCount */
        desc.desc7.redMask = 0xF00;    /* dwRBitMask */
        desc.desc7.greenMask = 0xF0;     /* dwGBitMask */
        desc.desc7.blueMask = 0xF;      /* dwBBitMask */
        desc.desc7.alphaMask = 0xF000;   /* dwRGBAlphaBitMask */
        desc.desc7.caps = 0x5000;   /* ddsCaps.dwCaps */

        /* the count starts at 1 when the free memory differs from 0x198C30 (the original's unsigned "> 0" test) */
        uint32_t more = (freeMem - 0x198C30u) != 0 ? 1u : 0u;
        device->cacheCount = more;
        if (more != 0) {
            for (;;) {
                uint32_t count = device->cacheCount;
                if (static_cast<int32_t>(count) >= 0xB4)
                    break;
                void *&cacheSurface = device->cacheSurfaces[count];
                hr = Hr(((DDCreateSurfaceFn)VT(renderTarget)[0x18 / 4])(renderTarget, &desc, &cacheSurface, NULL));
                if (hr != 0) {
                    if (hr == 0x8876017Cu) { /* DDERR_OUTOFVIDEOMEMORY: the cache is full */
                        GFX_TRACE("GFX ENGINE: %d cache surfaces created. Running out of video mem!", count); /* "%d cache surfaces created. Running out of video mem!" */
                        break;
                    }
                    ReportError(hr, "CreateCacheSurfaces"); /* "CreateCacheSurfaces" */
                    return false;
                }
                hr = Hr(((DDAvailVidMemFn)VT(renderTarget)[0x5C / 4])(renderTarget, caps, &total, &freeMem));
                if (hr != 0) {
                    ReportError(hr, "GetVideoMemory"); /* "GetVideoMemory" */
                    return false;
                }
                more = (freeMem - 0x198C30u) != 0 ? 1u : 0u;

                void *cacheManager = GfxRuntime::New(sizeof(GfxCacheManager));
                if (cacheManager != NULL)
                    static_cast<GfxCacheManager *>(cacheManager)->Construct(device->cacheSurfaces[count], NULL, device->objectDevice);
                device->cacheManagers[count] = cacheManager;
                count = device->cacheCount;
                if (device->cacheManagers[count] == NULL) {
                    GFX_TRACE("GFX ENGINE: Out of memory while creating CacheManager"); /* "GFX ENGINE: Out of memory while creating CacheManager" */
                    return false;
                }
                device->cacheCount = count + 1;
                if (more == 0)
                    break;
            }
        }
    }
    return true;
}

/* 0x18C0DEA0 */
bool InitHardware(GfxDevice *device)
{
    return GfxHardwareInit::Run(device);
}

} /* namespace engine::gfxengine */

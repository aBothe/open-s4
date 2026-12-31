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
#include <math.h>
#include "engine/gfxengine/ChopArithmetic.hpp"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/DisplayModeEnumerator.hpp"
#include "engine/gfxengine/opengl/quirks/SoftwareOnlyQuirk.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include "engine/WinApi.hpp"
#include "engine/GfxEngineHost.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"
#include "engine/gfxengine/ExportGlobals.hpp"
#include "engine/gfxengine/GfxCursorPlacement.hpp"
#include "engine/gfxengine/GfxCursorState.hpp"
#include "engine/gfxengine/GfxFrameState.hpp"
#include "engine/gfxengine/GfxPresentState.hpp"
#include "engine/gfxengine/IndexWaveTable.hpp"
#include "engine/gfxengine/MapViewGeometry.hpp"
#include "engine/gfxengine/SidePanelSize.hpp"
#include "engine/gfxengine/EngineCallbacks.hpp"
#include "engine/gfxengine/EngineSettings.hpp"
#include "engine/gfxengine/FoggingState.hpp"
#include "engine/gfxengine/RenderConfigurationCheck.hpp"
#include "engine/gfxengine/RenderDeviceCreation.hpp"
#include "engine/gfxengine/SoftwareRenderInit.hpp"
#include "engine/gfxengine/StaticGuiSurfaces.hpp"
#include "engine/gfxengine/TexturePageLoader.hpp"
#include "engine/gfxengine/MiniMap.hpp"
#include "engine/gfxengine/HeightLiftTable.hpp"
#include "engine/gfxengine/GfxDevice_InitHardware.hpp"
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/opengl/ScaledCursor.hpp"
#include "engine/gfxengine/opengl/VirtualScreen.hpp"

using engine::gfxengine::opengl::VirtualScreen;

namespace engine::gfxengine {

namespace {

/* the functions of the render setup that are still original */
struct OriginalRenderSetup {
    static void InitHardwareStep() { MiniMap::UpdateViewFrameSize(); }           /* 0x18C119D0 (rebuilt) */
    static void ResetRenderState() { HeightLiftTable::FillMain(); }              /* 0x18C06D30 (rebuilt) */
    static void SetRenderWindow(IGfxEngine *self, int a, int b)                   /* 0x18C0F9A0, stdcall, 3 args */
    { RebuiltGfxEngine::From(self)->SetCursorShape(a != 0, b); }
    static void SetCameraTriangle(IGfxEngine *self, int value)                    /* 0x18C07E00 (rebuilt) */
    { RebuiltGfxEngine::From(self)->SetCameraTriangleSize(value); }
    static bool InitHardware(GfxDevice *dev)                                      /* 0x18C0DEA0 (rebuilt) */
    { return engine::gfxengine::InitHardware(dev); }
    static bool CreateRenderDevice(GfxDevice *dev)                                /* 0x18C0D140, thiscall -> bool */
    { return dev->CreateRenderDevice(); }
};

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
    EngineSettings::ExclusiveModeSet() = 0;
    DirectDrawGlobal() = NULL;

    hardwareError = 0;
    softwareError = 0;
    videoModeActive = 0;
    renderingPossible = 0;
    mmxAllowed = 0;
    landscapeHardwareAvailable = 0;
    softwareAvailable = 0;

    GFX_TRACE("GFX ENGINE: Engine object successfully created.");
}

/* 0x18C0F5F0: the render object. The old device is destroyed and a new one is made; then the common init (NT4) or
 * CreateRenderDevice runs; then the camera step, and when the GUI mode is off the drawing mode and the ready check. */
bool RebuiltGfxEngine::InitRenderObject()
{
    GfxDevice *old = GfxDevice::Current();
    if (old == NULL) {
        GFX_TRACE("GFX ENGINE: Engine is not initialized!");
        OriginalRenderSetup::ResetRenderState();
        OriginalRenderSetup::SetRenderWindow(this, 1, 0);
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
    bool ok = RenderConfig().isNT4 != 0 ? dev->InitCommon() : OriginalRenderSetup::CreateRenderDevice(dev);
    OriginalRenderSetup::SetCameraTriangle(this, 0x180000);
    if (!ok)
        return false;
    if (RenderConfig().guiMode != 0)
        return true;

    StaticGuiSurfaces::Create(this);
    const bool initialized = LandscapeHardwareActive() ? OriginalRenderSetup::InitHardware(GfxDevice::Current())
                                                             : SoftwareRenderInit::Run(GfxDevice::Current());
    if (!initialized)
        return false;
    if (!TexturePageLoader::Run())
        return false;
    OriginalRenderSetup::ResetRenderState();
    OriginalRenderSetup::SetRenderWindow(this, 1, 0);
    GFX_TRACE("GFX ENGINE: Init complete.");
    return true;
}

/* 0x18C078B0: the software probe. The configuration block is saved, a probe configuration (isNT4, flags 2, no window,
 * the saved mode and size) is installed, the device is made if there is none, and the software creator runs on it
 * when no DirectDraw object exists. The device is destroyed again and the saved block is restored on every exit.
 * The result is stored in softwareError (+0x20). */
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
    probe.flags = GraphicsFlags::ObjectHardwareBit;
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
        softwareError = dev->CreateSoftware(saved.fullscreen, saved.hwnd);
    else
        softwareError = 0;

    /* the probe device is destroyed, the saved configuration is restored */
    dev = GfxDevice::Current();
    if (dev != NULL) {
        DeviceDtor(dev);
        GfxDelete(dev);
    }
    GfxDevice::Current() = NULL;
    RenderConfig() = saved;
    return softwareError == 0;
}

/* 0x18C05220: IGfxEngine::InitEngine. The configuration is copied to the global block. Then: the hardware check
 * (not with isNT4: error 0x17), the software probe (only when mmx is set: otherwise error 0x16), the reports of both,
 * the hardware object flags, the render step, and the render object. */
bool RebuiltGfxEngine::InitEngine(SGfxRenderConfiguration cfg, bool mmx, int &outSoftwareError, int &outHardwareError,
                                  int &outObjectHardwareError)
{
    mmxAllowed = mmx ? 1 : 0;
    outObjectHardwareError = 0x1B;

    RenderConfigurationCheck::Run(&cfg);
    RenderConfig() = cfg;

    if (cfg.isNT4 != 0) {
        hardwareError = 0x17;
        outHardwareError = 0x17;
        landscapeHardwareAvailable = 0;
    } else {
        landscapeHardwareAvailable = IsHardwareRenderingAvailable() ? 1 : 0;
        outHardwareError = (int)hardwareError;
    }

    opengl::quirks::SoftwareOnlyQuirk::Apply(cfg);
    opengl::quirks::SoftwareOnlyQuirk::Apply(RenderConfig());

    if (mmxAllowed != 0) {
        softwareAvailable = IsSoftwareRenderingAvailable() ? 1 : 0;
        outSoftwareError = (int)softwareError;
    } else {
        softwareError = 0x16;
        outSoftwareError = 0x16;
        softwareAvailable = 0;
    }

    GFX_TRACE(softwareAvailable ? "GFX ENGINE: Check setup: Software-rendering is possible."
                          : "GFX ENGINE: Check setup: Software-rendering is not possible.");
    GFX_TRACE(landscapeHardwareAvailable ? "GFX ENGINE: Check setup: Hardware-rendering is possible."
                          : "GFX ENGINE: Check setup: Hardware-rendering is not possible.");
    if (landscapeHardwareAvailable == 0 && softwareAvailable == 0) {
        GFX_TRACE("GFX ENGINE: Check setup: No possible render setup found!");
        return false;
    }

    /* hardware object rendering: the flag 2 of the configuration and the object's own flag (+0x24) */
    LayerFullRedraw() = 1;
    if (cfg.Has(GraphicsFlags::LandscapeAndObjectHardware) && objectHardwarePossible != 0) {
        GfxHardwareState::ObjectHardwareActive() = 1;
        GFX_TRACE("GFX ENGINE: Hardware object rendering enabled.");
    } else {
        GfxHardwareState::ObjectHardwareActive() = 0;
        GFX_TRACE("GFX ENGINE: Hardware object rendering disabled.");
    }
    if (objectHardwarePossible != 0) {
        GFX_TRACE("GFX ENGINE: Check setup: Hardware object rendering is possible.");
        outObjectHardwareError = 0;
    } else {
        GFX_TRACE("GFX ENGINE: Check setup: Hardware object rendering is not possible.");
        outObjectHardwareError = 0x1B;
    }

    OriginalRenderSetup::InitHardwareStep();
    if (!RenderDeviceCreation::Run())
        return false;

    if (hardwareError == 0 || softwareError == 0)
        renderingPossible = 1;

    /* the configuration must be possible: flag 1 needs hardware, otherwise software is needed */
    if (cfg.Has(GraphicsFlags::LandscapeHardware)) {
        if (landscapeHardwareAvailable == 0) {
            GFX_TRACE("GFX ENGINE: The requested render configuration is not available!");
            return false;
        }
    } else if (softwareAvailable == 0) {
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
    return DeviceQueries::ColourClass();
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
    bool was = dev->rebuiltSinceLastCheck != 0;
    dev->rebuiltSinceLastCheck = 0;
    return was;
}

/* 0x18C0FA30: the cursor shape; -1 (no shape set) reads as 0, and 0 is stored back */
int RebuiltGfxEngine::GetCursorShape()
{
    int shape = static_cast<int>(GfxCursorState::Unknown38FAC());
    if (shape == -1) {
        shape = 0;
        GfxCursorState::Unknown38FAC() = 0;
    }
    return shape;
}

/* 0x18C06D20 */
void RebuiltGfxEngine::EnableIconLayer(bool on)
{
    EngineSettings::IconLayerEnabled() = on ? 1 : 0;
}

/* 0x18C06D00 */
void RebuiltGfxEngine::SetIconCallbacks(GfxIconSelectProc select, GfxIconGetProc get)
{
    EngineCallbacks::IconSelect() = select;
    EngineCallbacks::IconGet() = get;
}

/* 0x18C06E10 */
void RebuiltGfxEngine::SetReloadCallback(GfxReloadProc proc)
{
    EngineCallbacks::Reload() = proc;
}

/* 0x18C06E20 */
void RebuiltGfxEngine::SetOwnerIDCallback(GfxOwnerIdProc proc)
{
    EngineCallbacks::OwnerId() = proc;
}

/* 0x18C06B50 */
void RebuiltGfxEngine::SetMiniMapColorCallback(GfxMiniMapColorProc proc)
{
    EngineCallbacks::MiniMapColor() = proc;
}

/* The map is drawn to the right of the side panel. On a screen taller than the panel that would leave the corner below
 * it undrawn (black, or old pixels), so there the map takes the whole width and the panel lies over it. */
void RebuiltGfxEngine::ApplyLeftGuiBorder()
{
    const SidePanelSize &panel = SidePanelSize::Instance();
    MapViewGeometry::LeftGuiBorderWidth() = panel.LeavesCornerBelow(MapViewGeometry::RenderHeight()) ? 0 : panel.width;
}

/* 0x18C06DB0 */
void RebuiltGfxEngine::SetWidthOfLeftGuiBorder(uint32_t width)
{
    SidePanelSize::Instance().width = static_cast<int32_t>(width);
    ApplyLeftGuiBorder();
}

/* 0x18C06E30 */
void RebuiltGfxEngine::SetTickCounterAddress(void *address)
{
    EngineSettings::TickCounterAddress() = address;
}

/* 0x18C06C00 */
void RebuiltGfxEngine::ForceMiniMapRefresh()
{
    GfxFrameState::MiniMapRefresh() = 1;
}

/* 0x18C06E40 */
void RebuiltGfxEngine::SetIndexWave1(uint32_t index, uint8_t value)
{
    IndexWaveTable::Instance().Store(1, index, value);
}

/* 0x18C07080 */
void RebuiltGfxEngine::SetIndexBorderstone(uint32_t index, uint8_t value)
{
    EngineSettings::BorderstoneValue() = value;
    EngineSettings::BorderstoneIndex() = index;
}

/* 0x18C07CA0 */
void RebuiltGfxEngine::SetFoggingUpdateMode(uint32_t mode)
{
    FoggingState::SetUpdateMode(mode);
}

/* 0x18C07E90: the integer times the float at 0x18C3A50C (CameraWidthFloat: 24.0 at load, then the camera triangle size,
 * set by SetCameraTriangleSize), times the DLL's constants at 0x18C333F0 (1.65f) and 0x18C3345C (0.03125f), rounded by
 * fistp and shifted right by 16. The original's x87 instructions, so the rounding is the same.
 *
 * Original (stdcall, ret 8; value = second stack argument):
 *   18c07e90: sub   esp, 8
 *   18c07e93: fild  dword ptr [esp + 0x10]      ; value
 *   18c07e97: fmul  dword ptr [0x18c3a50c]      ; CameraWidthFloat
 *   18c07e9d: fmul  dword ptr [0x18c333f0]      ; 1.65f
 *   18c07ea3: fmul  dword ptr [0x18c3345c]      ; 0.03125f
 *   18c07ea9: fistp qword ptr [esp]
 *   18c07ead: mov   eax, dword ptr [esp]        ; low 32 bits
 *   18c07eb1: sar   eax, 0x10
 *   18c07eb4: add   esp, 8
 *   18c07eb7: ret   8 */
// Origin (inferred): compiler-generated: a few x87 operations on stack arguments and globals, plain ret (no MMX, no
// pushal).
// Float to int: fistp under the process control word 0x0C7F that WinMain sets (24-bit precision, RC chop), so the
// conversion truncates. The DLL imports no _ftol (checked).
// The camera width (0x18C3A50C) times 1.65 (0x18C333F0) times 0.03125 (0x18C3345C), through fistp qword, then sar 16.
// The partial listing above is the same code; the full listing is below.
// Original 0x18C07E90-0x18C07EBA, 10 instructions:
//   18C07E90  sub esp, 8
//   18C07E93  fild dword ptr [esp + 0x10]          ; x87: int to float
//   18C07E97  fmul dword ptr [0x18c3a50c]          ; x87: arithmetic
//   18C07E9D  fmul dword ptr [0x18c333f0]          ; x87: arithmetic
//   18C07EA3  fmul dword ptr [0x18c3345c]          ; x87: arithmetic
//   18C07EA9  fistp qword ptr [esp]                ; x87: float to int, rounded by the control word
//   18C07EAD  mov eax, dword ptr [esp]
//   18C07EB1  sar eax, 0x10
//   18C07EB4  add esp, 8
//   18C07EB7  ret 8
int32_t RebuiltGfxEngine::GetRenderHeight(int32_t value)
{
    const float width = CameraViewState::CameraWidthFloat();
    /* fildl value; fmuls width; fmuls 1.65f; fmuls 0.03125f; fistpll: each product is one 24-bit step (chop), then the
     * fistp truncates (llrint follows MXCSR 0x7FA0) */
    const float scaled = ChopMultiply(value, width);
    const float scaledAgain = ChopMultiply(scaled, constants::kScale165);
    const float product = ChopMultiply(scaledAgain, constants::kThirtySecond);
    const int64_t rounded = __builtin_llrint(static_cast<double>(product));
    return static_cast<int32_t>(rounded) >> 16;
}

/* 0x18C07C40 */
void RebuiltGfxEngine::SetFoggingFadingStep(int32_t step)
{
    FoggingState::SetFadingStep(step);
}

/* 0x18C0F9A0: shape 0..0x23 from the cursor handle table; shape out of range does nothing. The cursor is shown or
 * hidden with ShowCursor when the state changes; SetCursor sets the cursor (its result is kept as the current cursor
 * when none was set); the window class cursor is replaced; the shape is kept at 0x18C38FAC. */
void RebuiltGfxEngine::SetCursorShape(bool show, int shape)
{
    if (shape < 0 || shape >= GfxCursorState::kCursorCount)
        return;
    uint8_t &shown = GfxCursorState::CursorShown();
    if (show) {
        if (shown == 0) {
            engine::winapi::user32::ShowCursor(1);
            shown = 1;
        }
    } else {
        if (shown != 0) {
            engine::winapi::user32::ShowCursor(0);
            shown = 0;
        }
    }
    /* on the virtual screen a copy at the picture's scale */
    const HCURSOR handle = opengl::ScaledCursor::For((HCURSOR)(uintptr_t)GfxCursorState::Cursors()[shape]);
    if (GfxCursorState::ClassCursor() == 0)
        GfxCursorState::ClassCursor() = (uint32_t)(uintptr_t)engine::winapi::user32::SetCursor(handle);
    else
        engine::winapi::user32::SetCursor(handle);
    engine::winapi::user32::SetClassLongA(RenderConfig().hwnd, -12 /* GCL_HCURSOR */, (LONG)(uintptr_t)handle);
    GfxCursorState::Unknown38FAC() = static_cast<uint32_t>(shape);
}

/* 0x18C0FA60: fix = true keeps the cursor at the mouse position (inside the window), in the box chosen by hide;
 * fix = false releases it. The shape is kept in unk08 while the cursor is fixed. */
void RebuiltGfxEngine::FixCursor(bool fix, bool hide)
{
    GfxDevice *dev = GfxDevice::Current();
    if (dev == NULL)
        return;
    const bool fixed = GfxCursorState::CursorClipped() != 0;
    if (fixed) {
        if (fix)
            return;
        SetCursorShape(true, unk08);
        GfxCursorPlacement::Set(dev->moveCursor, 0, 0, false);
        GfxCursorPlacement::Set(dev->zoomCursor, 0, 0, false);
        GfxCursorState::CursorClipped() = 0;
        return;
    }
    if (!fix)
        return;
    POINT pt = {0, 0};
    VirtualScreen::GetCursorPos(&pt);
    VirtualScreen::ScreenToClient(RenderConfig().hwnd, &pt);
    GfxCursorPlacement::Set(hide ? dev->zoomCursor : dev->moveCursor, pt.x, pt.y, true);
    unk08 = GetCursorShape();
    SetCursorShape(false, unk08);
    GfxCursorState::CursorClipped() = 1;
}

/* 0x18C0F850: the frame. A minimised window or the 0x18C40A5C flag ends with success. Without the device, or with
 * renderingStopped set, it ends with failure. With videoModeActive clear, the frame goes to the original blit 0x18C0EA50.
 * Otherwise the render surface (finalRenderSurface, 0 to w x h, w and h capped at 640 x 480) is blitted to the primary surface
 * (primarySurface) at (0x18C38FE0, 0x18C38FE4): IDirectDrawSurface::Blt through the wrapper's slot 0x14, DDBLT_WAIT, with the
 * global DDBLTFX at 0x18C66490. A failed blit is reported. */
bool RebuiltGfxEngine::ShowFrame()
{
    if (engine::winapi::user32::IsIconic(RenderConfig().hwnd))
        return true;
    if (GfxFrameState::ReinitCountdown() != 0)
        return true;
    GfxDevice *dev = GfxDevice::Current();
    if (dev == NULL) {
        GFX_TRACE("GFX ENGINE: Call to ShowFrame without initializing the engine!");
        return false;
    }
    if (dev->renderingStopped != 0)
        return false;
    if (videoModeActive == 0)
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
    const int32_t x0 = RenderConfig().x;
    const int32_t y0 = RenderConfig().y;
    const RECT src = {0, 0, (LONG)w, (LONG)h};
    const RECT dst = {x0, y0, x0 + (LONG)w, y0 + (LONG)h};
    const uint32_t hr = dev->primarySurface->Blit(
        &dst, dev->finalRenderSurface, &src, 0x200 /* DDBLT_WAIT */, GfxPresentState::BltFx());
    if (hr != 0) {
        ReportError(hr, "BlitFinalRenderSurfaceToPrimary");
        return false;
    }
    return true;
}

/* 0x18C0FC90: whether display mode 0..4 can be set. The video memory must hold the frame buffer of the surface (bits
 * per pixel from the surface, size from the surface) besides the mode's amount (0x1C2000, 0x2BF200, 0x480000, 0x780000;
 * 0xAFC800 for mode 4: width x height x 6), with a margin of 0xC350 and the extra 0x5CC600 or 0x173180 when the device flags say so. The
 * display modes are enumerated first (DirectDraw EnumDisplayModes with 0x18C10180 on the NT4 flag, the surface's slot
 * 0x20 with 0x18C100A0 otherwise); the result of each mode is kept in the device (resolutionPossible). */
/* the part that 0x18C0FC90 (IsResolutionPossible) and 0x18C0FE60 (CheckRenderConfiguration) share: with the device
 * set up and enough video memory for the mode, the display modes are enumerated, which fills resolutionPossible */
bool RebuiltGfxEngine::EnumerateModesFor(engine::ScreenMode::Id mode)
{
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
    hr = dev->primarySurface->GetBitDepth(&bpp);
    if (hr != 0) {
        ReportError(hr, "GetBitDepthWhileResChecking");
        return false;
    }
    uint32_t w = 0, h = 0;
    hr = dev->primarySurface->GetSize(&w, &h);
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
        free -= (dev->highTextureQuality != 0) ? 0x5CC600 : 0x173180;
    /* the mode's amount: width x height x 6 (the constants of the original), so also right for a configured size */
    const ScreenMode screen = ScreenMode::Of(mode);
    free -= screen.width * screen.height * 6;
    if (free < 0xC350) {
        GFX_TRACE("GFX ENGINE: Not enough video memory for requested mode!");
        return false;
    }

    /* the display modes, enumerated once; the callback fills resolutionPossible */
    if (RenderConfig().isNT4) {
        hr = dev->dd->vtable->EnumDisplayModes(dev->dd, 0, NULL, NULL, reinterpret_cast<void *>(&DisplayModeEnumerator::OnDirectDrawMode));
    } else {
        hr = dev->surface34->vtable->EnumModes(dev->surface34, 2, NULL, NULL, reinterpret_cast<void *>(&DisplayModeEnumerator::OnRenderTargetMode));
    }
    if (hr != 0) {
        ReportError(hr, "EnumeratingDisplayModes");
        return false;
    }
    return true;
}

bool RebuiltGfxEngine::IsResolutionPossible(engine::ScreenMode::Id mode)
{
    if (!engine::ScreenMode::IsLegal(mode) || !EnumerateModesFor(mode))
        return false;
    return GfxDevice::Current()->resolutionPossible[mode] != 0;
}

/* 0x18C0FA50 */
bool RebuiltGfxEngine::IsCursorVisible()
{
    return GfxCursorState::CursorShown() != 0;
}

/* 0x18C0FB40 */
bool RebuiltGfxEngine::IsCursorFixed()
{
    return GfxCursorState::CursorClipped() != 0;
}

/* 0x18C05CA0: without renderingPossible the answer is false; with it, the configuration's flag bit 0 */
bool RebuiltGfxEngine::IsHardwareEngine()
{
    if (renderingPossible == 0)
        return false;
    return LandscapeHardwareActive();
}

/* 0x18C02010 */
bool RebuiltGfxEngine::IsHardwareRenderingPossible()
{
    return landscapeHardwareAvailable != 0;
}

/* 0x18C02020 */
bool RebuiltGfxEngine::IsSoftwareRenderingPossible()
{
    return softwareAvailable != 0;
}

/* 0x18C02030: copies the whole 0x28-byte object (rep movsd, 10 dwords) and returns this */
RebuiltGfxEngine &RebuiltGfxEngine::CopyAssign(const RebuiltGfxEngine &source)
{
    uint32_t *dst = reinterpret_cast<uint32_t *>(this);
    const uint32_t *src = reinterpret_cast<const uint32_t *>(&source);
    for (int i = 0; i < 10; ++i)
        dst[i] = src[i];
    return *this;
}

RebuiltGfxEngine *CC_THISCALL S4R_RebuiltGfxEngine_CopyAssign(RebuiltGfxEngine *self, const RebuiltGfxEngine *source)
{
    return &self->CopyAssign(*source);
}

} /* namespace engine::gfxengine */

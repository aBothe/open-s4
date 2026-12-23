/*
 * RebuiltGfxEngine_Frame.cpp - the video mode and render environment exports of GfxEngine.dll as methods of
 * RebuiltGfxEngine (declarations in RebuiltGfxEngine.hpp, to be added by the integrator). Every function is tagged with
 * its address.
 *   RebuildRenderEnvironment    0x18C05CD0  stdcall, ret 0x2C (this + 40-byte configuration by value)
 *   EnableVideoMode             0x18C07380  stdcall, ret 8 (this, bool)
 *   IsHardwareRenderingAvailable 0x18C07720 thiscall, ret 0
 * The trace texts and the error codes are the original's. The SEH frame of IsHardwareRenderingAvailable (fs:[0]) is not
 * reproduced, as in IsSoftwareRenderingAvailable: it only restores the frame and does not throw here.
 */
#include "s4.h"
#include <string.h>
#include "engine/gfxengine/RebuiltGfxEngine.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"

namespace engine::gfxengine {

namespace {

/* 0x18C3907A: the hardware object rendering flag, set by RebuildRenderEnvironment */
inline uint8_t &HwObjectRenderingFlag() { return GAME_VAR(uint8_t, 0x18C3907A); }
/* 0x18C40900: the saved render configuration of EnableVideoMode (copied from 0x18C38FC8 before it is changed) */
inline engine::SGfxRenderConfiguration &RenderConfigBackup() { return GAME_VAR(engine::SGfxRenderConfiguration, 0x18C40900); }
/* 0x18C39054, 0x18C39058, 0x18C3905C: three int globals cleared with LayerCells() in the GUI mode (names not known) */
inline int32_t &GuiModeGlobal39054() { return GAME_VAR(int32_t, 0x18C39054); }
inline int32_t &GuiModeGlobal39058() { return GAME_VAR(int32_t, 0x18C39058); }
inline int32_t &GuiModeGlobal3905C() { return GAME_VAR(int32_t, 0x18C3905C); }

/* the original helpers of this part (conventions from their prologues and ret N) */

/* 0x18C10520, cdecl, one argument (the configuration), plain ret: clears the low two flag bits when isNT4 is set */
inline void ValidateRenderConfig(engine::SGfxRenderConfiguration *cfg)
{ ((void(CC_CDECL *)(engine::SGfxRenderConfiguration *))0x18C10520)(cfg); }
/* 0x18C02050, cdecl, two arguments, plain ret: sets the size values of the map layer (called with 0, 0 in the GUI mode) */
inline void SetLayerSizeZero()
{ ((void(CC_CDECL *)(uint32_t, uint32_t))0x18C02050)(0, 0); }
/* 0x18C119D0, cdecl, no arguments */
inline void InitHardwareStep()
{ ((void(CC_CDECL *)())0x18C119D0)(); }
/* 0x18C08270, stdcall, (this, index), ret 8: releases the surface slot 'index' of the device (result not used here) */
inline void ReleaseVideoSlot(IGfxEngine *self, int index)
{ ((bool(CC_STDCALL *)(IGfxEngine *, int))0x18C08270)(self, index); }
/* 0x18C080B0, stdcall, (this, index, desc), ret 0xC: creates the video surface of slot 'index'; -1 is the failure value */
inline int32_t CreateVideoSlot(IGfxEngine *self, int index, const void *desc)
{ return ((int32_t(CC_STDCALL *)(IGfxEngine *, int, const void *))0x18C080B0)(self, index, desc); }
/* 0x18C08430, stdcall, (this, index, bool), ret 0xC: makes the slot 'index' the active one (result not used here) */
inline void ActivateVideoSlot(IGfxEngine *self, int index, bool active)
{ ((bool(CC_STDCALL *)(IGfxEngine *, int, bool))0x18C08430)(self, index, active); }
/* 0x18C0F5F0, cdecl, one argument (this), plain ret: the render object setup (the rebuilt InitRenderObject, hooked) */
inline bool InitRenderObjectAt(IGfxEngine *self)
{ return ((bool(CC_CDECL *)(IGfxEngine *))0x18C0F5F0)(self); }
/* 0x18C05CD0, stdcall, (this, 10 dwords of configuration), ret 0x2C: RebuildRenderEnvironment (the hook of this file) */
inline bool RebuildRenderEnvironmentAt(IGfxEngine *self, engine::SGfxRenderConfiguration cfg)
{ return ((bool(CC_STDCALL *)(IGfxEngine *, engine::SGfxRenderConfiguration))0x18C05CD0)(self, cfg); }
/* 0x18C01000, thiscall (self = the device), three stack arguments, ret 0xC: the hardware probe of the device; the
 * result is the error code (0 when hardware rendering is possible) and the out byte receives a flag */
inline uint32_t ProbeHardwareDevice(GfxDevice *dev, uint8_t *outFlag, uint32_t dwordAtCfgPlusOne, HWND hwnd)
{ return ((uint32_t(CC_THISCALL *)(GfxDevice *, uint8_t *, uint32_t, HWND))0x18C01000)(dev, outFlag, dwordAtCfgPlusOne, hwnd); }

} /* namespace */

/* 0x18C05CD0: RebuildRenderEnvironment (stdcall, ret 0x2C; this first, then the configuration by value).
 * Returns false when the engine has no render flag (renderFlag, +0x15) or when the configuration is not available.
 * Otherwise: the hardware object flag is set from the configuration's flag bit 1 and hwObjectPossible, the configuration
 * is validated (0x18C10520; the copy passed in is the one the original edits, and the copy is what is stored), the GUI
 * mode clears the map layer globals, the render configuration is stored, the full redraw flag is set, and the render
 * object is made (0x18C0F5F0, its result is the result). */
bool RebuiltGfxEngine::RebuildRenderEnvironment(engine::SGfxRenderConfiguration cfg)
{
    if (renderFlag == 0)
        return false;

    /* the flag test reads the configuration before the validation (0x18C10520 changes the flags only with isNT4) */
    bool hwObject = (cfg.flags & GFX_CFG_OBJECT_HW) != 0 && hwObjectPossible != 0;
    HwObjectRenderingFlag() = hwObject ? 1 : 0;
    if (hwObject)
        GFX_TRACE("GFX ENGINE: Hardware object rendering enabled.");
    else
        GFX_TRACE("GFX ENGINE: Hardware object rendering disabled.");

    ValidateRenderConfig(&cfg);

    /* the GUI mode (guiMode, byte +2 of the configuration) resets the map layer */
    if (cfg.guiMode) {
        LayerCells() = 0;
        GuiModeGlobal39054() = 0;
        GuiModeGlobal39058() = 0;
        GuiModeGlobal3905C() = 0;
        SetLayerSizeZero();
    }

    /* the configuration (read after the validation) must be available: the landscape hardware bit (bit 0) asks for the
     * hardware, otherwise the software renderer */
    bool available;
    if ((cfg.flags & GFX_CFG_LANDSCAPE_HW) != 0)
        available = hwAvailable != 0;
    else
        available = swAvailable != 0;
    if (!available) {
        GFX_TRACE("GFX ENGINE: The requested render configuration is not available!");
        return false;
    }

    RenderConfig() = cfg;
    LayerFullRedraw() = 1;
    InitHardwareStep();
    return InitRenderObjectAt(this);
}

/* 0x18C07380: EnableVideoMode (stdcall, ret 8; this, bool). The byte of the argument is compared with renderSetupFlag
 * (+0x14). Nothing happens without a device (the global 0x18C664F4) or when the flag already has the wanted value.
 * Switching off restores the saved configuration and rebuilds the environment with it. Switching on saves the
 * configuration (0x18C40900), makes it a 640x480 GUI configuration in mode 0 with the landscape bits cleared, rebuilds the
 * environment, then creates the video slot 0 with the descriptor {0, 0, 640, 480, 0} and activates it. The flag is set
 * before the configuration is saved, and it stays set when the rebuild fails (the original does the same). */
bool RebuiltGfxEngine::EnableVideoMode(uint8_t on)
{
    if (GfxDevice::Current() == NULL)
        return false;
    if (on == renderSetupFlag)
        return false;

    if (on == 0) {
        /* 0x18C074A4..0x18C074E8: off */
        renderSetupFlag = 0;
        RenderConfig() = RenderConfigBackup();
        ReleaseVideoSlot(this, 0);
        engine::SGfxRenderConfiguration cfg = RenderConfig();
        if (RebuildRenderEnvironmentAt(this, cfg))
            return true;
        GFX_TRACE("GFX ENGINE: Could not exit video mode!");
        return false;
    }

    /* 0x18C073BF..0x18C07414: on */
    renderSetupFlag = 1;
    RenderConfigBackup() = RenderConfig();
    engine::SGfxRenderConfiguration &live = RenderConfig();
    live.flags &= 0xFFFFFFFCu;   /* and al,0xFE / and al,0xFD on the low byte: bits 0 and 1 of the flags */
    live.guiMode = true;         /* mov byte [0x18C38FCA], 1 */
    live.mode = static_cast<GfxResolutionMode>(0);
    live.width = 640;
    live.height = 480;
    engine::SGfxRenderConfiguration cfg = RenderConfig();
    if (!RebuildRenderEnvironmentAt(this, cfg)) {
        GFX_TRACE("GFX ENGINE: Could not set video mode!");
        return false;
    }

    /* 0x18C0743A..0x18C07493: the slot 0 surface with the descriptor {x = 0, y = 0, width = 640, height = 480, flag = 0} */
    struct VideoSurfaceDesc {
        int32_t x;
        int32_t y;
        int32_t width;
        int32_t height;
        uint8_t flag;
    };
    VideoSurfaceDesc desc;
    desc.x = 0;
    desc.y = 0;
    desc.width = 640;
    desc.height = 480;
    desc.flag = 0;
    ReleaseVideoSlot(this, 0);
    if (CreateVideoSlot(this, 0, &desc) == -1) {
        GFX_TRACE("GFX ENGINE: Could not create video surface!");
        return false;
    }
    ActivateVideoSlot(this, 0, true);
    return true;
}

/* 0x18C07720: IsHardwareRenderingAvailable (thiscall, ret 0). The check runs only without a device or when the device's
 * flags 0x6F4 and 0x6F5 are both clear. It saves the configuration and puts a probe configuration in its place (the
 * byte 0 is 1, isNT4 is 0, flags 2, the mode, width and height are kept; hwnd and the position are 0). Without a device,
 * a new one (0x76C bytes) is made; a failed allocation or construction reports the error and restores the configuration.
 * The probe (0x18C01000) runs on the device with the saved configuration's hwnd and its bytes 1..4; hwError (+0x1C)
 * receives its result. The device is then destroyed and the saved configuration is restored. The result is hwError == 0. */
bool RebuiltGfxEngine::IsHardwareRenderingAvailable()
{
    GfxDevice *dev = GfxDevice::Current();
    if (dev != NULL && (dev->initFlag6F5 != 0 || dev->initFlag6F4 != 0))
        return false;

    /* 0x18C0776E..0x18C077D5: the saved configuration (esp+0x3C) and the probe configuration (esp+0x14) */
    engine::SGfxRenderConfiguration saved = RenderConfig();
    engine::SGfxRenderConfiguration probe;
    probe.f00 = 1;
    probe.fullscreen = false;
    probe.guiMode = false;
    probe.isNT4 = false;
    probe.flags = 2;
    probe.mode = saved.mode;
    probe.hwnd = 0;
    probe.width = saved.width;
    probe.height = saved.height;
    probe.x = 0;
    probe.y = 0;
    probe.f20 = 0;
    probe.f24 = 0;
    RenderConfig() = probe;

    if (dev == NULL) {
        /* 0x18C077D7..0x18C07805: the device object (0x76C bytes) and its construction */
        void *mem = GfxNew(0x76C);
        void *made = (mem != NULL) ? DeviceCtor(mem) : NULL;
        dev = static_cast<GfxDevice *>(made);
        GfxDevice::Current() = dev;
        if (dev == NULL) {
            GFX_TRACE("GFX ENGINE: GFX ENGINE: Couldn't create gfx engine interface object!");
            RenderConfig() = saved;
            return false;
        }
    }

    /* 0x18C07841..0x18C078A5: the probe on the device, then the device is destroyed and the configuration restored.
     * The probe's three stack arguments are the out byte of this (+0x24), the dword at the saved configuration's
     * byte 1 (an unaligned read: fullscreen, guiMode, isNT4 and the low byte of the flags) and the saved hwnd. */
    uint32_t dwordAtOne;
    memcpy(&dwordAtOne, reinterpret_cast<uint8_t *>(&saved) + 1, sizeof(dwordAtOne));
    hwError = ProbeHardwareDevice(dev, &hwObjectPossible, dwordAtOne, saved.hwnd);

    GfxDevice *old = GfxDevice::Current();
    if (old != NULL) {
        DeviceDtor(old);
        GfxDelete(old);
    }
    GfxDevice::Current() = NULL;
    RenderConfig() = saved;
    return hwError == 0;
}

} /* namespace engine::gfxengine */

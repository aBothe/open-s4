/*
 * IGfxEngine_Init.cpp - the render setup of IGfxEngine (GfxEngine.dll), rebuilt from docs\InitEngine-chain.asm.txt:
 *   InitEngine                    0x18C05220  stdcall, ret 0x3C: this, cfg (40 bytes by value), mmx, swError*, hwError*, hwInfo*
 *   IsSoftwareRenderingAvailable  0x18C078B0  thiscall, ret 0: the software probe (runs only when mmx is set)
 *   InitRenderObject              0x18C0F5F0  cdecl, ret 0: the render device (InitCommon or CreateRenderDevice) and the tail
 * The trace texts and the error codes are the original's. The SEH frames (fs:[0]) of the original are not reproduced:
 * they only restore the frame around the C++ calls, which do not throw here.
 *
 * Engine object fields (offsets into IGfxEngine, from the listing): +0x15 render flag, +0x16 mmx (the software probe is
 * allowed), +0x17 hardware rendering possible, +0x18 software rendering possible, +0x1C hardware error code,
 * +0x20 software error code, +0x24 hardware object rendering possible.
 */
#include "s4.h"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/GfxDevice.hpp"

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

inline uint8_t *Bytes(IGfxEngine *self) { return reinterpret_cast<uint8_t *>(self); }
inline uint32_t &Word(IGfxEngine *self, unsigned off) { return *reinterpret_cast<uint32_t *>(Bytes(self) + off); }

/* a new device object, as the original makes it: operator new(0x76C), then the constructor 0x18C0EE50 */
GfxDevice *NewDevice()
{
    void *raw = GfxNew(sizeof(GfxDevice));
    return raw ? (GfxDevice *)DeviceCtor(raw) : NULL;
}

} /* namespace */

/* 0x18C0F5F0: the render object. The old device is destroyed and a new one is made; then the common init (NT4) or
 * CreateRenderDevice runs; then the camera step, and when the GUI mode is off the drawing mode and the ready check. */
bool S4R_GfxInitRenderObject(IGfxEngine *self)
{
    GfxDevice *old = GfxDevice::Current();
    if (old == NULL) {
        GFX_TRACE("GFX ENGINE: Engine is not initialized!");
        ResetRenderState();
        SetRenderWindow(self, 1, 0);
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
    SetCameraTriangle(self, 0x180000);
    if (!ok)
        return false;
    if (RenderConfig().guiMode != 0)
        return true;

    DeviceUnknown08A40(self);
    if (!DeviceDrawMode(GfxDevice::Current(), (RenderConfig().flags & 1) != 0))
        return false;
    if (!DeviceReady(GfxDevice::Current()))
        return false;
    ResetRenderState();
    SetRenderWindow(self, 1, 0);
    GFX_TRACE("GFX ENGINE: Init complete.");
    return true;
}

/* 0x18C078B0: the software probe. The configuration block is saved, a probe configuration (isNT4, flags 2, no window,
 * the saved mode and size) is installed, the device is made if there is none, and the software creator runs on it
 * when no DirectDraw object exists. The device is destroyed again and the saved block is restored on every exit. */
bool S4R_GfxIsSoftwareRenderingAvailable(IGfxEngine *self)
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
        Word(self, 0x20) = dev->CreateSoftware(saved.fullscreen, saved.hwnd);
    else
        Word(self, 0x20) = 0;

    /* the probe device is destroyed, the saved configuration is restored */
    dev = GfxDevice::Current();
    if (dev != NULL) {
        DeviceDtor(dev);
        GfxDelete(dev);
    }
    GfxDevice::Current() = NULL;
    RenderConfig() = saved;
    return Word(self, 0x20) == 0;
}

/* 0x18C05220: IGfxEngine::InitEngine. The configuration is copied to the global block. Then: the hardware check
 * (not with isNT4: error 0x17), the software probe (only when mmx is set: otherwise error 0x16), the reports of both,
 * the hardware object flags, the render step, and the render object. */
bool S4R_IGfxEngine_InitEngine(IGfxEngine *self, SGfxRenderConfiguration cfg, bool mmx, int *swError, int *hwError,
                               int *hwInfo)
{
    uint8_t *s = Bytes(self);
    s[0x16] = mmx ? 1 : 0;
    *hwInfo = 0x1B;

    ValidateRenderConfig(&cfg);
    RenderConfig() = cfg;

    if (cfg.isNT4 != 0) {
        Word(self, 0x1C) = 0x17;
        *hwError = 0x17;
        s[0x17] = 0;
    } else {
        s[0x17] = IsHardwareRenderingAvailable(self) ? 1 : 0;
        *hwError = (int)Word(self, 0x1C);
    }

    if (s[0x16] != 0) {
        s[0x18] = S4R_GfxIsSoftwareRenderingAvailable(self) ? 1 : 0;
        *swError = (int)Word(self, 0x20);
    } else {
        Word(self, 0x20) = 0x16;
        *swError = 0x16;
        s[0x18] = 0;
    }

    GFX_TRACE(s[0x18] ? "GFX ENGINE: Check setup: Software-rendering is possible."
                      : "GFX ENGINE: Check setup: Software-rendering is not possible.");
    GFX_TRACE(s[0x17] ? "GFX ENGINE: Check setup: Hardware-rendering is possible."
                      : "GFX ENGINE: Check setup: Hardware-rendering is not possible.");
    if (s[0x17] == 0 && s[0x18] == 0) {
        GFX_TRACE("GFX ENGINE: Check setup: No possible render setup found!");
        return false;
    }

    /* hardware object rendering: the flag 2 of the configuration and the object's own flag (+0x24) */
    GAME_VAR(uint8_t, 0x18C3906B) = 1;
    if ((cfg.flags & 2) != 0 && s[0x24] != 0) {
        GAME_VAR(uint8_t, 0x18C3907A) = 1;
        GFX_TRACE("GFX ENGINE: Hardware object rendering enabled.");
    } else {
        GAME_VAR(uint8_t, 0x18C3907A) = 0;
        GFX_TRACE("GFX ENGINE: Hardware object rendering disabled.");
    }
    if (s[0x24] != 0) {
        GFX_TRACE("GFX ENGINE: Check setup: Hardware object rendering is possible.");
        *hwInfo = 0;
    } else {
        GFX_TRACE("GFX ENGINE: Check setup: Hardware object rendering is not possible.");
        *hwInfo = 0x1B;
    }

    InitHardwareStep();
    if (!InitRenderStep())
        return false;

    if (Word(self, 0x1C) == 0 || Word(self, 0x20) == 0)
        s[0x15] = 1;

    /* the configuration must be possible: flag 1 needs hardware, otherwise software is needed */
    if ((cfg.flags & 1) != 0) {
        if (s[0x17] == 0) {
            GFX_TRACE("GFX ENGINE: The requested render configuration is not available!");
            return false;
        }
    } else if (s[0x18] == 0) {
        GFX_TRACE("GFX ENGINE: The requested render configuration is not available!");
        return false;
    }

    return S4R_GfxInitRenderObject(self);
}
} /* namespace engine::gfxengine */

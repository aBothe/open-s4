/*
 * GfxDevice.hpp - the 0x76C-byte object at 0x18C664F4 (GfxEngine.dll), made by the render object setup (0x18C0F5F0)
 * and by the software probe (0x18C078B0).
 *
 * GUESS: the name comes from the job of the object (it holds the DirectDraw object, the clippers, the surfaces, the
 * cursors and the render surfaces of the engine); the original has no class name for it. Field names come from their
 * use in the listings (docs\InitEngine-chain.asm.txt); unnamed ranges are kept as bytes.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXDEVICE_HPP
#define S4R_ENGINE_GFXENGINE_GFXDEVICE_HPP

#include "engine/gfxengine/GfxCursor.hpp"
#include "engine/ScreenMode.hpp"
#include <stddef.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "msvc6.h"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/GfxRenderTarget.hpp"
#include "engine/directx/IDirectDraw7.hpp"
#include "engine/directx/IDirectDrawClipper.hpp"
#include "engine/directx/IDirectDrawSurface7.hpp"

namespace engine::gfxengine::opengl {
class TriangleRenderer;
}

namespace engine::gfxengine {

struct GfxCacheManager;

class GfxDevice {
public:
    /* the object pointer of the engine (0x18C664F4); NULL when there is no device */
    static GfxDevice *&Current() { return GAME_VAR(GfxDevice *, (GFX_ADDR(S4R_objectRecords) + 0x628)); }
    /* the same dword as Current(), read as an integer (the delta prologue compares it as a number) */
    static int32_t &CurrentWord() { return GAME_VAR(int32_t, (GFX_ADDR(S4R_objectRecords) + 0x628)); }
    /* the device a register of a transliterated body holds (the draw bodies keep the pointer as a 32-bit word) */
    static GfxDevice *FromWord(uint32_t word) { return reinterpret_cast<GfxDevice *>(static_cast<uintptr_t>(word)); }
    /* 0x18C3B378: a flag of CreateSoftware, cleared on entry (its meaning is not known; the name comes from its use) */
    static uint8_t &CreateFlag() { static uint8_t value = {}; return value; }

    /* 0x18C01950: the software DirectDraw creator. Creates the IDirectDraw object (stored here and in the global
     * 0x18C40958), sets the cooperative level and the mode, and the primary, test and capability surfaces.
     * Returns 0 on success, or the error code of the failed step (the original's values, kept). */
    uint32_t CreateSoftware(bool fullscreen, void *hwnd);

    /* 0x18C0C5C0: the common init (the cursors, the DirectDraw objects, the surfaces of the render engine). */
    bool InitCommon();

    /* 0x18C0D140 (thiscall, ret 0, bool in al): the render device creation, the "Interface 7" sibling of InitCommon
     * (DirectDrawCreateEx, the IDirectDraw7 object kept at +0x34 for the cooperative level, mode and clippers). */
    bool CreateRenderDevice();

    /* 0x18C0E980 (thiscall, ret 8, bool in al): copies the final render surface into the DIB through a memory DC of the
     * window's DC. Returns false when the surface is lost (DDERR_SURFACELOST). */
    bool BlitToDib(HWND hwnd, uint32_t dib);

    uint32_t vertices;      /* +0x00 the address of the landscape vertex buffer (landscape::TextureBatch) */
    engine::directx::IDirectDraw7 *dd;   /* +0x04 IDirectDraw (the same pointer as the global 0x18C40958) */
    engine::directx::IDirectDrawClipper *primaryClipper; /* +0x08 (CreateClipper, SetHWnd) */
    engine::directx::IDirectDrawClipper *clipper2;       /* +0x0C */
    uint32_t unused10;                                   /* +0x10 the original's IDirect3D7 */
    opengl::TriangleRenderer *landscapeRenderer;         /* +0x14 */
    opengl::TriangleRenderer *objectRenderer;            /* +0x18 */
    uint8_t reserved1C[0x34 - 0x1C];                     /* the viewport (GfxViewport) */
    GfxRenderTarget *surface34;     /* +0x34 the render target of the non-NT4 path (GfxRenderTarget.hpp; the type is an invention:
                                       its interface is not known, the calls it receives are) */
    GfxSurface *landscapeSurface;   /* +0x38 wrapper: the landscape surface of the common init ("CreateLandscapeSurface") */
    GfxSurface *finalRenderSurface; /* +0x3C wrapper: the final render surface; ShowFrame blits it to the primary */
    GfxSurface *testSurface;        /* +0x40 wrapper (test surface in CreateSoftware, released by the cleanup) */
    GfxSurface *primarySurface;     /* +0x44 primary surface wrapper */
    GfxSurface *landscapeTextures[44];      /* +0x48 the texture wrappers of the landscape */
    GfxSurface *objectTextures[2];          /* +0xF8 */
    GfxSurface *objectTexturesSystem[2];    /* +0x100 */
    GfxSurface *minimapSurface;     /* +0x108 minimap surface wrapper */
    GfxSurface *minimapAreaSurface; /* +0x10C minimap area surface wrapper */
    GfxSurface *guiSurfaces[14];    /* +0x110 the GUI surface wrappers; the last (+0x144) is the camera window's */
    GfxSurface *moveCursorSurface;  /* +0x148 move cursor surface wrapper */
    GfxSurface *zoomCursorSurface;  /* +0x14C zoom cursor surface wrapper */
    uint8_t reserved150[0x6F4 - 0x150];
    uint8_t initFlag6F4;    /* +0x6F4 the common init is done (the engine is initialized) */
    uint8_t initFlag6F5;    /* +0x6F5 the same flag, checked by IsSoftwareRenderingAvailable */
    uint8_t resolutionPossible[engine::ScreenMode::kCount]; /* +0x6F6 per display mode 0..4: the mode can be set (filled by the mode enumeration) */
    uint8_t rebuiltSinceLastCheck;        /* +0x6FB set when the device is created or its surfaces are restored; read and cleared by IsGfxEngineRebuilded */
    GfxCacheManager *pictureManagers[2]; /* +0x6FC 0x9A4 bytes each; they begin with a GfxCacheManager */
    int32_t hardwareDrawCount;           /* +0x704 counted by the object draw of the hardware path */
    uint32_t sceneCount;                 /* +0x708 the lock count of the landscape scene */
    uint8_t reserved70C[0x718 - 0x70C];
    uint8_t renderingStopped;        /* +0x718 rendering is stopped (a lost primary surface, exclusive mode gone); ShowFrame stops */
    uint8_t highTextureQuality;        /* +0x719 GraphicsFlags::HighTextureQuality; the software mode forces it */
    uint8_t pageFlipping;        /* +0x71A a fullscreen primary surface flips pages: not GraphicsFlags::ForceBlit */
    uint8_t reserved71B;
    GfxCursor moveCursor;            /* +0x71C the cursor object of the surface 0x148 (loaded by 0x18C10340) */
    GfxCursor zoomCursor;            /* +0x744 the cursor object of the surface 0x14C (loaded by 0x18C10340) */
};

/* hook entries (0x18C01950 and 0x18C0C5C0, thiscall): the entry points of the DLL */
uint32_t CC_THISCALL S4R_GfxDevice_CreateSoftware(GfxDevice *self, bool fullscreen, void *hwnd);
bool CC_THISCALL S4R_GfxDevice_InitCommon(GfxDevice *self);
bool CC_THISCALL S4R_GfxDevice_CreateRenderDevice(GfxDevice *self);
bool CC_THISCALL S4R_GfxDevice_BlitToDib(GfxDevice *self, HWND hwnd, uint32_t dib);

static_assert(offsetof(GfxDevice, dd) == 0x04, "GfxDevice::dd");
static_assert(offsetof(GfxDevice, primaryClipper) == 0x08, "GfxDevice::primaryClipper");
static_assert(offsetof(GfxDevice, clipper2) == 0x0C, "GfxDevice::clipper2");
static_assert(offsetof(GfxDevice, landscapeRenderer) == 0x14, "GfxDevice::landscapeRenderer");
static_assert(offsetof(GfxDevice, objectRenderer) == 0x18, "GfxDevice::objectRenderer");
static_assert(offsetof(GfxDevice, surface34) == 0x34, "GfxDevice::surface34");
static_assert(offsetof(GfxDevice, landscapeSurface) == 0x38, "GfxDevice::landscapeSurface");
static_assert(offsetof(GfxDevice, finalRenderSurface) == 0x3C, "GfxDevice::finalRenderSurface");
static_assert(offsetof(GfxDevice, testSurface) == 0x40, "GfxDevice::testSurface");
static_assert(offsetof(GfxDevice, primarySurface) == 0x44, "GfxDevice::primarySurface");
static_assert(offsetof(GfxDevice, landscapeTextures) == 0x48, "GfxDevice::landscapeTextures");
static_assert(offsetof(GfxDevice, guiSurfaces) == 0x110, "GfxDevice::guiSurfaces");
static_assert(offsetof(GfxDevice, pictureManagers) == 0x6FC, "GfxDevice::pictureManagers");
static_assert(offsetof(GfxDevice, hardwareDrawCount) == 0x704, "GfxDevice::hardwareDrawCount");
static_assert(offsetof(GfxDevice, sceneCount) == 0x708, "GfxDevice::sceneCount");
static_assert(offsetof(GfxDevice, minimapSurface) == 0x108, "GfxDevice::minimapSurface");
static_assert(offsetof(GfxDevice, minimapAreaSurface) == 0x10C, "GfxDevice::minimapAreaSurface");
static_assert(offsetof(GfxDevice, moveCursorSurface) == 0x148, "GfxDevice::moveCursorSurface");
static_assert(offsetof(GfxDevice, zoomCursorSurface) == 0x14C, "GfxDevice::zoomCursorSurface");
static_assert(offsetof(GfxDevice, initFlag6F4) == 0x6F4, "GfxDevice::initFlag6F4");
static_assert(offsetof(GfxDevice, initFlag6F5) == 0x6F5, "GfxDevice::initFlag6F5");
static_assert(offsetof(GfxDevice, resolutionPossible) == 0x6F6, "GfxDevice::resolutionPossible");
static_assert(offsetof(GfxDevice, rebuiltSinceLastCheck) == 0x6FB, "GfxDevice::rebuiltSinceLastCheck");
static_assert(offsetof(GfxDevice, renderingStopped) == 0x718, "GfxDevice::renderingStopped");
static_assert(offsetof(GfxDevice, highTextureQuality) == 0x719, "GfxDevice::highTextureQuality");
static_assert(offsetof(GfxDevice, pageFlipping) == 0x71A, "GfxDevice::pageFlipping");
static_assert(offsetof(GfxDevice, moveCursor) == 0x71C, "GfxDevice::moveCursor");
static_assert(offsetof(GfxDevice, zoomCursor) == 0x744, "GfxDevice::zoomCursor");
static_assert(sizeof(GfxDevice) == 0x76C, "GfxDevice size (operator new(0x76C) in the original)");

} /* namespace engine::gfxengine */

#endif

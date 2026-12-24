/*
 * GfxSurfaceCreate.cpp - the surface creation of GfxEngine.dll, rebuilt (original at 0x18C04450, ret 0x28, thiscall with
 * ten stack arguments). The engine's table entry at 0x18C331EC holds the function; S4R_GfxInstallSurfacePatch stores
 * the rebuilt function there once GfxEngine.dll is loaded.
 *
 * The original fills a DDSURFACEDESC in the engine's data (the descriptor at 0x18C407A8, its pixel format at 0x18C407F0,
 * its desc.caps at 0x18C40810) and calls IDirectDraw::CreateSurface (vtable slot 6) with it. The names of the fields are
 * the DirectX 7 ones; the values are the DDSD_*, DDPF_* and DDSCAPS_* constants of ddraw.h:
 *   desc.flags        dwFlags: 0x1 CAPS, 0x2 HEIGHT, 0x4 WIDTH, 0x20 BACKBUFFERCOUNT, 0x1000 PIXELFORMAT
 *   desc.formatFlags        pixel format dwFlags: 0x40 RGB, 0x1 ALPHAPIXELS
 *   desc.caps          DDSCAPS dwCaps: 0x4 BACKBUFFER, 0x8 COMPLEX, 0x10 FLIP, 0x40 OFFSCREENPLAIN, 0x200 PRIMARYSURFACE,
 *                    0x800 SYSTEMMEMORY, 0x1000 TEXTURE, 0x2000 3DDEVICE, 0x4000 VIDEOMEMORY
 * Parameters (the names are deduced from the paths below, not from the original's symbols):
 *   width, height       the surface size
 *   useVideoMemory      a4: 0 asks for system memory in the original, else video memory
 *   wants3DDevice       a5: adds DDSCAPS_3DDEVICE (0x2000) to a non-texture surface, and to the primary 0x218 path (0x2218)
 *   isTexture           a6: TEXTURE caps; with pixelFormatKind 2 the 4444 format (alpha mask)
 *   pixelFormatKind     a7: 1 is 555 (15-bit), 2 the 4444 format for textures, other is 565 (16-bit)
 *   isPrimary           a8: the primary surface path (PRIMARYSURFACE)
 *   wantsBackBuffer     a10: with isPrimary, FLIP|COMPLEX and one back buffer (0x21 and 0x218)
 *   wantsFlipChain      a9 with a10 (offscreen path): video memory flip chain with BACKBUFFERCOUNT (caps 0x4018, flags 0x1027)
 * Rebuild difference: when useVideoMemory is 0 the rebuild asks for video memory first and, if CreateSurface fails,
 * creates the surface in system memory as the original does (kVideoFirst is false, so this is off).
 * Rebuild difference: the offscreen 2D surfaces of the sizes in IsKeyedSourceSize are created in system memory even when
 * the engine asks for video memory (the frame drops from about 350 ms to 80 ms of blit time). The sizes come from the
 * Romans 1 timing log of the ddraw shim; see README.md "Known issue: slow frames in a mission".
 */
#include "s4.h"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/DdpfFlags.hpp"
#include "engine/gfxengine/DdsCaps.hpp"
#include "engine/gfxengine/DdsdFlags.hpp"
#include "engine/gfxengine/GfxSurfaceDescPair.hpp"

#define ddsd               ((void *)0x18C407A8)            /* the DDSURFACEDESC passed to CreateSurface */

namespace engine {

using namespace gfxengine;

/* the memory choice of the rebuild: video memory first for useVideoMemory == 0 */
static const bool kVideoFirst = false; /* tested: video memory for the system-memory surfaces made the frame slower (about 970 ms against 415 ms) */

/* the descriptor's caps are set; CreateSurface(this, ddsd, out, 0) through vtable slot 6 */
static long CallCreateSurface(void *ddObj, void **out)
{
    return ((long (CC_STDCALL *)(void *, void *, void **, void *))VFUNC(ddObj, 6))(ddObj, ddsd, out, NULL);
}

/* 0x18C04450 (rebuilt): the surface creation; the entry of the engine's table at 0x18C331EC */
static long CC_THISCALL S4R_GfxCreateSurface(void *self, void *ddObj, unsigned width, unsigned height,
                                              unsigned char useVideoMemory, unsigned char wants3DDevice,
                                              unsigned char isTexture, unsigned pixelFormatKind,
                                              unsigned char isPrimary, unsigned char wantsFlipChain,
                                              unsigned char wantsBackBuffer)
{
    GfxSurfaceDescPair::Desc7 &desc = GfxSurfaceDescPair::StaticDesc7();
    desc.flags = kDdsdCaps;
    uint32_t caps;
    if (isPrimary) {
        caps = kDdscapsPrimarySurface;
        desc.caps = caps;
        if (wantsBackBuffer) {
            caps = kDdscapsPrimarySurface | kDdscapsFlip | kDdscapsComplex;
            desc.caps = caps;
            desc.flags = kDdsdCaps | kDdsdBackBufferCount;
            desc.backBufferCount = 1;
            if (wants3DDevice) {
                caps |= kDdscaps3DDevice;
                desc.caps = caps;
            }
        }
    } else {
        desc.width = width;
        desc.flags = kDdsdCaps | kDdsdHeight | kDdsdWidth | kDdsdPixelFormat;
        desc.height = height;
        desc.formatFlags = kDdpfRgb;
        desc.fourCC = 0;
        desc.bitCount = 0x10;
        if (pixelFormatKind == 1) {
            desc.redMask = 0x7C00; /* 555 */
            desc.greenMask = 0x3E0;
        } else {
            desc.redMask = 0xF800; /* 565 */
            desc.greenMask = 0x7E0;
        }
        desc.blueMask = 0x1F;
        desc.alphaMask = 0;
        if (isTexture) {
            if (pixelFormatKind == 2) {
                desc.redMask = 0xF00; /* 4444 */
                desc.greenMask = 0xF0;
                desc.blueMask = 0xF;
                desc.alphaMask = 0xF000;
                desc.formatFlags = kDdpfRgb | kDdpfAlphaPixels;
            }
            caps = kDdscapsTexture;
        } else {
            caps = kDdscapsOffscreenPlain;
        }
        /* the memory choice: 0 asks for system memory in the original */
        if (useVideoMemory == 0 && kVideoFirst)
            caps |= kDdscapsVideoMemory;
        else if (useVideoMemory == 0)
            caps |= kDdscapsSystemMemory;
        else
            caps |= kDdscapsVideoMemory;
        desc.caps = caps;
        if (wants3DDevice && !isTexture) {
            caps |= kDdscaps3DDevice;
            desc.caps = caps;
        }
        if (wantsFlipChain && wantsBackBuffer) {
            caps |= kDdscapsVideoMemory | kDdscapsFlip | kDdscapsComplex;
            desc.flags = kDdsdCaps | kDdsdHeight | kDdsdWidth | kDdsdPixelFormat | kDdsdBackBufferCount;
            desc.caps = caps;
            desc.backBufferCount = 1;
        }
    }

    /* rebuild difference: 2D offscreen surfaces (not 3D, not flip, not textures) go to system memory even when the engine
     * asks for video memory. They are the sources of the color-keyed blits into the back buffer, which took about 350 ms per
     * frame from video memory (Romans 1 timing log); from system memory the frame takes about 80 ms and the picture is correct.
     * Textures keep their video memory: moving them too drew the landscape and objects black. */
    if (!isPrimary && (desc.caps & kDdscapsOffscreenPlain) && !(desc.caps & kDdscaps3DDevice) && !(desc.caps & kDdscapsFlip))
        desc.caps = (desc.caps & ~(uint32_t)kDdscapsVideoMemory) | kDdscapsSystemMemory;
    void **out = (void **)((unsigned char *)self + 4); /* the engine stores the surface at this+4 */
    long hr = CallCreateSurface(ddObj, out);
    if (hr != 0 && kVideoFirst && useVideoMemory == 0 && (desc.caps & kDdscapsVideoMemory)) {
        /* video memory failed: the original's system memory surface */
        desc.caps = (desc.caps & ~(uint32_t)kDdscapsVideoMemory) | kDdscapsSystemMemory;
        hr = CallCreateSurface(ddObj, out);
    }
    return hr;
}

/* installs the rebuilt function into the engine's table, once the engine is loaded; the entry must still hold the
 * original address (0x18C04450) */
void S4R_GfxInstallSurfacePatch()
{
    static bool done = false;
    HMODULE gfx = GetModuleHandleA("GfxEngine.dll");
    if (!gfx)
        return;
    /* the entry hooks of the GfxEngine render path (GfxEngineHooks.cpp): installed once, before InitEngine runs */
    engine::gfxengine::S4R_GfxInstallHooks((unsigned char *)gfx);
    if (done)
        return;
    unsigned char *base = (unsigned char *)gfx;
    void **slot = (void **)(base + (0x18C331ECu - 0x18C00000u));
    void *original = base + (0x18C04450u - 0x18C00000u);
    if (*slot != original)
        return;
    done = true;
    DWORD old = 0;
    VirtualProtect(slot, sizeof(void *), PAGE_READWRITE, &old);
    *slot = (void *)S4R_GfxCreateSurface;
    VirtualProtect(slot, sizeof(void *), old, &old);
    S4R_Log("GfxEngine surface creation: rebuilt function installed (same behaviour as the original)");
}
}

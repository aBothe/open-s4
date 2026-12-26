/*
 * GfxSurfaceCreate.cpp - the surface creation of GfxEngine.dll, rebuilt (original at 0x18C04450, ret 0x28, thiscall with
 * ten stack arguments): slot 0x2C of the surface vtable (GfxSurfaceVTables.cpp).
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
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "s4.h"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/DdpfFlags.hpp"
#include "engine/gfxengine/DdsCaps.hpp"
#include "engine/gfxengine/DdsdFlags.hpp"
#include "engine/gfxengine/GfxSurfaceDescPair.hpp"
#include "engine/gfxengine/GfxSurfaceNonNt4.hpp"

#define ddsd               ((void *)GFX_ADDR(S4R_surfaceDescs))            /* the DDSURFACEDESC passed to CreateSurface */

namespace engine {

using namespace gfxengine;

/* the descriptor's caps are set; CreateSurface(this, ddsd, out, 0) through vtable slot 6 */
static long CallCreateSurface(void *ddObj, void **out)
{
    return ((long (CC_STDCALL *)(void *, void *, void **, void *))VFUNC(ddObj, 6))(ddObj, ddsd, out, NULL);
}

/* 0x18C04450 (rebuilt): the surface creation; slot 0x2C of the non-NT4 surface vtable */
long CC_THISCALL S4R_GfxCreateSurface(void *self, void *ddObj, unsigned width, unsigned height,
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
        if (useVideoMemory == 0)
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

    void **out = (void **)((unsigned char *)self + 4); /* the engine stores the surface at this+4 */
    return CallCreateSurface(ddObj, out);
}

/* installs the GfxEngine render path hooks (GfxEngineHooks.cpp) once GfxEngine.dll is loaded, before InitEngine runs */
void S4R_GfxInstallRenderHooks()
{
    HMODULE gfx = GetModuleHandleA("GfxEngine.dll");
    if (gfx)
        engine::gfxengine::S4R_GfxInstallHooks((unsigned char *)gfx);
}
}

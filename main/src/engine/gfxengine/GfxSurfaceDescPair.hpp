/*
 * GfxSurfaceDescPair.hpp - GfxSurfaceDescPair: a DDSURFACEDESC2 (0x7C bytes) followed by a DDSURFACEDESC (0x6C bytes).
 * Its constructor 0x18C03490 (rebuilt) zeroes both and sets their dwSize and pixel format dwSize. The DLL has static
 * objects of it at 0x18C407A8 and 0x18C40C68.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXSURFACEDESCPAIR_HPP
#define S4R_ENGINE_GFXENGINE_GFXSURFACEDESCPAIR_HPP

#include <stddef.h>
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxSurfaceDescPair {
    struct Desc7 {                      /* DDSURFACEDESC2, the fields the rebuild sets */
        uint32_t size;                  /* +0x00 0x7C */
        uint32_t flags;                 /* +0x04 */
        uint32_t height;                /* +0x08 */
        uint32_t width;                 /* +0x0C */
        uint8_t unknown10[0x14 - 0x10];
        uint32_t backBufferCount;       /* +0x14 dwBackBufferCount */
        uint8_t unknown18[0x48 - 0x18];
        uint32_t formatSize;            /* +0x48 ddpfPixelFormat.dwSize, 0x20 */
        uint32_t formatFlags;           /* +0x4C */
        uint32_t fourCC;                /* +0x50 */
        uint32_t bitCount;              /* +0x54 */
        uint32_t redMask;               /* +0x58 */
        uint32_t greenMask;             /* +0x5C */
        uint32_t blueMask;              /* +0x60 */
        uint32_t alphaMask;             /* +0x64 */
        uint32_t caps;                  /* +0x68 ddsCaps.dwCaps */
        uint8_t unknown6C[0x7C - 0x6C];
    };

    Desc7 desc7;                        /* +0x00 */
    uint32_t desc1[0x6C / 4];           /* +0x7C DDSURFACEDESC: [0] dwSize, [0x48 / 4] the pixel format dwSize */

    /* 0x18C03490: returns this */
    GfxSurfaceDescPair *Construct();

    /* 0x18C407A8: the DDSURFACEDESC2 of the static pair of the DLL (the descriptor that CreateSurface gets; the values are
       the DDSD_*, DDPF_* and DDSCAPS_* constants of ddraw.h) */
    static Desc7 &StaticDesc7() { return GAME_VAR(Desc7, 0x18C407A8); }
};

static_assert(offsetof(GfxSurfaceDescPair::Desc7, backBufferCount) == 0x14, "backBufferCount");
static_assert(offsetof(GfxSurfaceDescPair::Desc7, formatSize) == 0x48, "formatSize");
static_assert(offsetof(GfxSurfaceDescPair::Desc7, caps) == 0x68, "caps");
static_assert(offsetof(GfxSurfaceDescPair, desc1) == 0x7C, "desc1");
static_assert(sizeof(GfxSurfaceDescPair) == 0xE8, "GfxSurfaceDescPair size");

/* hook entry of 0x18C03490 (thiscall) */
GfxSurfaceDescPair *CC_THISCALL S4R_GfxSurfaceDescPair_Construct(GfxSurfaceDescPair *self);

/* hook entry of 0x18C07ED0 (no arguments): the static pair at 0x18C40C68 is constructed and returned (the original is a
 * jump to the constructor with ecx set to that object) */
GfxSurfaceDescPair *CC_CDECL S4R_GfxSurfaceDescPair_ConstructStatic();

} // namespace engine::gfxengine

#endif

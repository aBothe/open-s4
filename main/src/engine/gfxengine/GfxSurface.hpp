/*
 * GfxSurface.hpp - GfxSurface: the surface wrapper of GfxEngine.dll (made by NewSurface, 0x18C04390; 0x10 bytes). It
 * holds two inner IDirectDrawSurface7 pointers and a flag. The original has two vtables for it, the two derived classes:
 * GfxSurfaceNonNt4 (0x18C331C0, constructor 0x18C04420) uses the surface at +0x04, GfxSurfaceNt4 (0x18C33214,
 * constructor 0x18C049A0) the one at +0x08. All names are GUESSES from the code and the call sites.
 *
 * The virtual functions are declared in the order of the original's 21 slots (the byte offset is in the comment). There
 * is no virtual destructor: slot 0 releases the inner surface, then the owner frees the block.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXSURFACE_HPP
#define S4R_ENGINE_GFXENGINE_GFXSURFACE_HPP

#include "msvc6.h"
#include <stddef.h>

namespace engine::gfxengine {

class GfxSurface {
public:
    static constexpr uint32_t kBlitKeySource = 0x8000;              /* DDBLT_KEYSRC */
    static constexpr uint32_t kSurfaceLost = 0x887601C2;            /* DDERR_SURFACELOST */

    virtual uint32_t Destroy() = 0;                                              /* 0x00: Release of the inner surface */
    virtual uint32_t Restore() = 0;                                              /* 0x04 */
    virtual uint32_t IsLost() = 0;                                               /* 0x08 */
    virtual uint32_t FillRect(int32_t left, int32_t top, int32_t right, int32_t bottom, void *fx) = 0; /* 0x0C */
    virtual uint32_t ColorFill(void *fx) = 0;                                    /* 0x10: fx NULL: the static solid fill */
    virtual uint32_t Blit(const void *destination, GfxSurface *source, const void *sourceRectangle, uint32_t flags,
                          void *fx = NULL) = 0;                                  /* 0x14 */
    virtual uint32_t Flip() = 0;                                                 /* 0x18 */
    virtual uint32_t Lock(uint32_t *pitch, void **bits, uint32_t unused) = 0;    /* 0x1C */
    virtual uint32_t Unlock() = 0;                                               /* 0x20 */
    virtual uint32_t GetDC(HDC *dc) = 0;                                         /* 0x24 */
    virtual uint32_t ReleaseDC(HDC dc) = 0;                                      /* 0x28 */
    /* 0x2C: creates the surface on a DirectDraw object; the byte arguments are read as bytes */
    virtual uint32_t Create(void *directDraw, uint32_t width, uint32_t height, uint8_t useVideoMemory,
                            uint8_t wants3DDevice, uint8_t isTexture, uint32_t pixelFormatKind, uint8_t isPrimary,
                            uint8_t wantsFlipChain, uint8_t wantsBackBuffer) = 0;
    virtual uint32_t SetColorKey(uint32_t flags, void *colourKey) = 0;           /* 0x30 */
    virtual uint32_t GetPixelFormat(uint8_t *is555) = 0;                         /* 0x34 */
    virtual uint32_t GetBitDepth(uint32_t *bits) = 0;                            /* 0x38 */
    virtual uint32_t GetSize(uint32_t *width, uint32_t *height) = 0;             /* 0x3C */
    virtual uint32_t SetClipper(void *clipper) = 0;                              /* 0x40 */
    virtual void *Inner() = 0;                                                   /* 0x44: the wrapped surface */
    virtual void *SetInner(void *surface) = 0;                                   /* 0x48: returns the argument */
    virtual void *BackBuffer() = 0;                                              /* 0x4C */
    virtual uint8_t Flag() { return flag; }                                      /* 0x50: 0x18C04440, 0x18C049C0 */

    void *surface4;       /* +0x04 the surface of the non-NT4 path */
    void *wrapped8;       /* +0x08 the surface of the NT4 path */
    uint8_t flag;         /* +0x0C set by SetInner */
};

static_assert(offsetof(GfxSurface, surface4) == 0x04, "GfxSurface::surface4");
static_assert(offsetof(GfxSurface, wrapped8) == 0x08, "GfxSurface::wrapped8");
static_assert(offsetof(GfxSurface, flag) == 0x0C, "GfxSurface::flag");
static_assert(sizeof(GfxSurface) == 0x10, "GfxSurface (operator new(0x10) in the original)");

} // namespace engine::gfxengine

#endif

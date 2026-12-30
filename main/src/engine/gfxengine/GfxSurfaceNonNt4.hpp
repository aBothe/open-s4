/*
 * GfxSurfaceNonNt4.hpp - GfxSurfaceNonNt4: the surface wrapper of GfxEngine.dll on the non-NT4 path (vtable 0x18C331C0,
 * made by the constructor 0x18C04420; the name is a GUESS from the path). Its methods use the surface at +0x04. All
 * methods are thiscall with the arguments of GfxSurface.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXSURFACENONNT4_HPP
#define S4R_ENGINE_GFXENGINE_GFXSURFACENONNT4_HPP

#include "engine/gfxengine/GfxSurface.hpp"

namespace engine::gfxengine {

class GfxSurfaceNonNt4 final : public GfxSurface {
public:
    /* 0x18C04420: zeroes the three fields */
    GfxSurfaceNonNt4();

    uint32_t Destroy() override;                  /* 0x18C04990: Release of surface4 (0 when there is none) */
    uint32_t Restore() override;                  /* 0x18C04980 */
    uint32_t IsLost() override;                   /* 0x18C04970 */
    uint32_t FillRect(int32_t left, int32_t top, int32_t right, int32_t bottom, void *fx) override; /* 0x18C04850, ret 0x14 */
    /* 0x18C047F0, ret 4: Blt with DDBLT_ASYNC|DDBLT_COLORFILL on the whole surface; the DDBLTFX is the argument, or the
     * global one at 0x18C40890 when it is NULL */
    uint32_t ColorFill(void *fx) override;
    /* 0x18C04600, ret 0x14: Blt of surface4 from source->surface4, repeated while busy */
    uint32_t Blit(const void *destination, GfxSurface *source, const void *sourceRectangle, uint32_t flags,
                  void *fx) override;
    uint32_t Flip() override;                     /* 0x18C045F0: Flip(NULL, DDFLIP_WAIT) */
    /* 0x18C04910, ret 0xC: Lock(NULL, desc, DDLOCK_WAIT, NULL); *pitch and *bits from the desc; the third argument is not
     * read */
    uint32_t Lock(uint32_t *pitch, void **bits, uint32_t unused) override;
    uint32_t Unlock() override;                   /* 0x18C04960 */
    uint32_t GetDC(HDC *dc) override;             /* 0x18C048C0, ret 4: repeated while busy */
    uint32_t ReleaseDC(HDC dc) override;          /* 0x18C048F0, ret 4 */
    /* 0x18C04450, ret 0x28 (GfxSurfaceCreate.cpp): the surface goes to surface4 */
    uint32_t Create(void *directDraw, uint32_t width, uint32_t height, uint8_t useVideoMemory, uint8_t wants3DDevice,
                    uint8_t isTexture, uint32_t pixelFormatKind, uint8_t isPrimary, uint8_t wantsFlipChain,
                    uint8_t wantsBackBuffer) override;
    uint32_t SetColorKey(uint32_t flags, void *colourKey) override; /* 0x18C046D0, ret 8 */
    /* 0x18C046F0, ret 4: writes whether the green mask is 555 to *is555 and calls the fill-colour packers */
    uint32_t GetPixelFormat(uint8_t *is555) override;
    uint32_t GetBitDepth(uint32_t *bits) override;                  /* 0x18C04780, ret 4 */
    uint32_t GetSize(uint32_t *width, uint32_t *height) override;   /* 0x18C047C0, ret 8 */
    uint32_t SetClipper(void *clipper) override;  /* 0x18C046B0, ret 4 */
    void *Inner() override;                       /* 0x18C04650: surface4 */
    void *SetInner(void *surface) override;       /* 0x18C04660, ret 4: stores surface4 and sets the flag */
    void *BackBuffer() override;                  /* 0x18C04670: GetAttachedSurface(back buffer); NULL when it fails */
};

static_assert(sizeof(GfxSurfaceNonNt4) == 0x10, "GfxSurfaceNonNt4");

} /* namespace engine::gfxengine */

#endif

/*
 * GfxSurfaceNt4.hpp - GfxSurfaceNt4: the surface wrapper of GfxEngine.dll on the NT4 path (vtable 0x18C33214, made by
 * the constructor 0x18C049A0; the name is a GUESS from the path). Its methods use the surface at +0x08. All methods are
 * thiscall with the arguments of GfxSurface.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXSURFACENT4_HPP
#define S4R_ENGINE_GFXENGINE_GFXSURFACENT4_HPP

#include "engine/gfxengine/GfxSurface.hpp"

namespace engine::gfxengine {

class GfxSurfaceNt4 final : public GfxSurface {
public:
    /* 0x18C049A0: zeroes wrapped8 and the flag; surface4 is not written */
    GfxSurfaceNt4();

    uint32_t Destroy() override;                  /* 0x18C04EE0: Release of wrapped8 (0 when there is none) */
    uint32_t Restore() override;                  /* 0x18C04ED0 */
    uint32_t IsLost() override;                   /* 0x18C04EC0 */
    uint32_t FillRect(int32_t left, int32_t top, int32_t right, int32_t bottom, void *fx) override; /* 0x18C04DA0, ret 0x14 */
    uint32_t ColorFill(void *fx) override;        /* 0x18C04D40, ret 4 */
    /* 0x18C04B60, ret 0x14: Blt of wrapped8 from source->wrapped8, repeated while busy */
    uint32_t Blit(const void *destination, GfxSurface *source, const void *sourceRectangle, uint32_t flags,
                  void *fx) override;
    uint32_t Flip() override;                     /* 0x18C04B50: Flip(NULL, DDFLIP_WAIT) */
    uint32_t Lock(uint32_t *pitch, void **bits, uint32_t unused) override; /* 0x18C04E60, ret 0xC */
    uint32_t Unlock() override;                   /* 0x18C04EB0 */
    uint32_t GetDC(HDC *dc) override;             /* 0x18C04E10, ret 4 */
    uint32_t ReleaseDC(HDC dc) override;          /* 0x18C04E40, ret 4 */
    /* 0x18C049D0, ret 0x28: CreateSurface on the DirectDraw object of the first argument, the surface goes to wrapped8;
     * the desc is at 0x18C40824 */
    uint32_t Create(void *directDraw, uint32_t width, uint32_t height, uint8_t useVideoMemory, uint8_t wants3DDevice,
                    uint8_t isTexture, uint32_t pixelFormatKind, uint8_t isPrimary, uint8_t wantsFlipChain,
                    uint8_t wantsBackBuffer) override;
    uint32_t SetColorKey(uint32_t flags, void *colourKey) override; /* 0x18C04C20, ret 8 */
    /* 0x18C04C40, ret 4: *is555 is set when the green mask is 0x3E0, and the three static solid fills (DdBltFx at
     * 0x18C40890, the objects at 0x18C3B730 and 0x18C3B6C8) are packed */
    uint32_t GetPixelFormat(uint8_t *is555) override;
    uint32_t GetBitDepth(uint32_t *bits) override;                  /* 0x18C04CD0, ret 4 */
    uint32_t GetSize(uint32_t *width, uint32_t *height) override;   /* 0x18C04D10, ret 8 */
    uint32_t SetClipper(void *clipper) override;  /* 0x18C04C00, ret 4 */
    void *Inner() override;                       /* 0x18C04BB0: wrapped8 */
    void *SetInner(void *surface) override;       /* 0x18C04BC0, ret 4: stores wrapped8 and sets the flag */
    /* 0x18C04BD0: GetAttachedSurface(DDSCAPS_BACKBUFFER) of wrapped8; NULL when it fails */
    void *BackBuffer() override;
};

static_assert(sizeof(GfxSurfaceNt4) == 0x10, "GfxSurfaceNt4");

} /* namespace engine::gfxengine */

#endif

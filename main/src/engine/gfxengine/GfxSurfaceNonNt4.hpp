/*
 * GfxSurfaceNonNt4.hpp - GfxSurfaceNonNt4: the surface wrapper of GfxEngine.dll on the non-NT4 path (vtable 0x18C331C0,
 * made by the constructor 0x18C04420). The name is a GUESS from the path: the NT4 path uses the same methods with the
 * vtable 0x18C33214 (constructor 0x18C049A0), and the shared slots read the inner surface at +0x08 instead of +0x04.
 * GfxSurface (GfxSurface.hpp, the methods 0x18C04C00 to 0x18C04EE0) is the other wrapper class.
 *
 * Layout (from the constructors and the methods):
 *   +0x00 vtable
 *   +0x04 surface4: the IDirectDrawSurface7 that GfxSurfaceCreate (0x18C04450) stores; the methods of this vtable use it
 *   +0x08 wrapped8: a second inner surface (the NT4 path's surface; the methods 0x18C04B50, 0x18C04B60, 0x18C049D0 use it)
 *   +0x0C flag: set by the setters (SetSurface4, SetWrapped), read by GetFlag
 *
 * Every method is a static member taking the wrapper as its first argument. The S4R_GfxSurfaceNonNt4_<Name> functions
 * are the hook entries (thiscall, with the original's stack arguments and ret N); they forward to the members.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXSURFACENONNT4_HPP
#define S4R_ENGINE_GFXENGINE_GFXSURFACENONNT4_HPP

#include <stddef.h>
#include "msvc6.h"

namespace engine::gfxengine {

class GfxSurfaceNonNt4 {
public:
    static constexpr int kSlotCount = 21;
    static void *const kVtableNonNt4[kSlotCount]; /* of the constructor 0x18C04420 (DLL: 0x18C331C0); GfxSurfaceVTables.cpp */
    static void *const kVtableNt4[kSlotCount];    /* of the NT4 constructor 0x18C049A0 (DLL: 0x18C33214) */

    const void *vtable;   /* +0x00 */
    void *surface4;       /* +0x04 */
    void *wrapped8;       /* +0x08 */
    uint8_t flag;         /* +0x0C */

    /* 0x18C04420, thiscall, no arguments, returns this: the non-NT4 constructor (zeroes the three fields) */
    static GfxSurfaceNonNt4 *Construct(GfxSurfaceNonNt4 *self);
    /* 0x18C049A0, thiscall, no arguments, returns this: the NT4 constructor (vtable 0x18C33214, surface4 not written) */
    static GfxSurfaceNonNt4 *ConstructNt4(GfxSurfaceNonNt4 *self);
    /* 0x18C04440, thiscall, returns the flag byte (only al is set) */
    static uint8_t GetFlag(GfxSurfaceNonNt4 *self);
    /* 0x18C049C0, the same code as GetFlag, in the vtable slot 0xA4 */
    static uint8_t GetFlagSecond(GfxSurfaceNonNt4 *self);
    /* 0x18C045F0, thiscall, no arguments: Flip(NULL, DDFLIP_WAIT) on surface4 */
    static uint32_t FlipWait(GfxSurfaceNonNt4 *self);
    /* 0x18C04B50, thiscall, no arguments: Flip(NULL, DDFLIP_WAIT) on wrapped8 */
    static uint32_t FlipWaitWrapped(GfxSurfaceNonNt4 *self);
    /* 0x18C04600, thiscall, five stack arguments (ret 0x14): Blt of surface4 from source->surface4, repeated while busy */
    static uint32_t Blit(GfxSurfaceNonNt4 *self, void *dest, GfxSurfaceNonNt4 *source, void *srcRect, uint32_t flags,
                         void *fx);
    /* 0x18C04B60, the same as Blit on wrapped8 (ret 0x14) */
    static uint32_t BlitWrapped(GfxSurfaceNonNt4 *self, void *dest, GfxSurfaceNonNt4 *source, void *srcRect,
                                uint32_t flags, void *fx);
    /* 0x18C04650, thiscall, returns surface4 */
    static void *GetSurface4(GfxSurfaceNonNt4 *self);
    /* 0x18C04660, thiscall, one stack argument (ret 4): stores surface4, sets the flag; returns the argument */
    static void *SetSurface4(GfxSurfaceNonNt4 *self, void *surface);
    /* 0x18C04670, thiscall, no arguments: GetAttachedSurface(back buffer) of surface4; NULL when it fails */
    static void *GetBackBuffer(GfxSurfaceNonNt4 *self);
    /* 0x18C046B0, thiscall, one stack argument (ret 4): SetClipper on surface4 */
    static uint32_t SetClipper(GfxSurfaceNonNt4 *self, void *clipper);
    /* 0x18C046D0, thiscall, two stack arguments (ret 8): SetColorKey(flags, key) on surface4 */
    static uint32_t SetColorKey(GfxSurfaceNonNt4 *self, uint32_t flags, void *key);
    /* 0x18C046F0, thiscall, one stack argument (ret 4): GetPixelFormat of surface4; writes whether the green mask is 555 to
     * *is555 and calls the fill-colour packers of the original */
    static uint32_t GetPixelFormat(GfxSurfaceNonNt4 *self, uint8_t *is555);
    /* 0x18C04780, thiscall, one stack argument (ret 4): GetPixelFormat of surface4, *bits = its RGB bit count */
    static uint32_t GetBitDepth(GfxSurfaceNonNt4 *self, uint32_t *bits);
    /* 0x18C047C0, thiscall, two stack arguments (ret 8): GetSurfaceDesc of surface4, *width and *height from the desc */
    static uint32_t GetSize(GfxSurfaceNonNt4 *self, uint32_t *width, uint32_t *height);
    /* 0x18C047F0, thiscall, one stack argument (ret 4): Blt with DDBLT_ASYNC|DDBLT_COLORFILL on the whole surface;
     * the DDBLTFX is the argument, or the global one at 0x18C40890 when it is NULL */
    static uint32_t ColorFill(GfxSurfaceNonNt4 *self, void *fx);
    /* 0x18C04850, thiscall, five stack arguments (ret 0x14): the same fill with the rectangle (left, top, right, bottom) */
    static uint32_t FillRect(GfxSurfaceNonNt4 *self, int32_t left, int32_t top, int32_t right, int32_t bottom, void *fx);
    /* 0x18C048C0, thiscall, one stack argument (ret 4): GetDC(surface4, hdc), repeated while busy */
    static uint32_t GetDC(GfxSurfaceNonNt4 *self, void *hdc);
    /* 0x18C048F0, thiscall, one stack argument (ret 4): ReleaseDC(surface4, hdc) */
    static uint32_t ReleaseDC(GfxSurfaceNonNt4 *self, void *hdc);
    /* 0x18C04910, thiscall, three stack arguments (ret 0xC): Lock(NULL, desc, DDLOCK_WAIT, NULL); *pitch and *bits from the
     * desc; the third argument is not read */
    static uint32_t Lock(GfxSurfaceNonNt4 *self, uint32_t *pitch, void **bits, uint32_t unused);
    /* 0x18C04960, thiscall, no arguments: Unlock(NULL) on surface4 */
    static uint32_t Unlock(GfxSurfaceNonNt4 *self);
    /* 0x18C04970, thiscall, no arguments: IsLost of surface4 */
    static uint32_t IsLost(GfxSurfaceNonNt4 *self);
    /* 0x18C04980, thiscall, no arguments: Restore of surface4 */
    static uint32_t Restore(GfxSurfaceNonNt4 *self);
    /* 0x18C04990, thiscall, no arguments: Release of surface4 (eax is 0 when there is none) */
    static uint32_t Destroy(GfxSurfaceNonNt4 *self);
    /* 0x18C049D0, thiscall, ten stack arguments (ret 0x28): the NT4 path's CreateSurface on the DirectDraw object of the
     * first argument, the surface goes to wrapped8; the desc is at 0x18C40824 */
    static uint32_t CreateSurface(GfxSurfaceNonNt4 *self, void *ddObj, uint32_t width, uint32_t height,
                                  uint8_t useVideoMemory, uint8_t wants3DDevice, uint8_t isTexture,
                                  uint32_t pixelFormatKind, uint8_t isPrimary, uint8_t wantsFlipChain,
                                  uint8_t wantsBackBuffer);
    /* 0x18C04BB0, thiscall, no arguments, returns wrapped8 */
    static void *GetWrapped(GfxSurfaceNonNt4 *self);
    /* 0x18C04BC0, thiscall, one stack argument (ret 4): stores wrapped8, sets the flag; returns the argument */
    static void *SetWrapped(GfxSurfaceNonNt4 *self, void *surface);
};

static_assert(offsetof(GfxSurfaceNonNt4, vtable) == 0x00, "GfxSurfaceNonNt4::vtable");
static_assert(offsetof(GfxSurfaceNonNt4, surface4) == 0x04, "GfxSurfaceNonNt4::surface4");
static_assert(offsetof(GfxSurfaceNonNt4, wrapped8) == 0x08, "GfxSurfaceNonNt4::wrapped8");
static_assert(offsetof(GfxSurfaceNonNt4, flag) == 0x0C, "GfxSurfaceNonNt4::flag");

/* hook entries of the methods above (thiscall, the original's arguments and ret N) */
GfxSurfaceNonNt4 *CC_THISCALL S4R_GfxSurfaceNonNt4_Construct(GfxSurfaceNonNt4 *self);
GfxSurfaceNonNt4 *CC_THISCALL S4R_GfxSurfaceNonNt4_ConstructNt4(GfxSurfaceNonNt4 *self);
uint8_t CC_THISCALL S4R_GfxSurfaceNonNt4_GetFlag(GfxSurfaceNonNt4 *self);
uint8_t CC_THISCALL S4R_GfxSurfaceNonNt4_GetFlagSecond(GfxSurfaceNonNt4 *self);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_FlipWait(GfxSurfaceNonNt4 *self);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_FlipWaitWrapped(GfxSurfaceNonNt4 *self);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_Blit(GfxSurfaceNonNt4 *self, void *dest, GfxSurfaceNonNt4 *source,
                                               void *srcRect, uint32_t flags, void *fx);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_BlitWrapped(GfxSurfaceNonNt4 *self, void *dest, GfxSurfaceNonNt4 *source,
                                                      void *srcRect, uint32_t flags, void *fx);
void *CC_THISCALL S4R_GfxSurfaceNonNt4_GetSurface4(GfxSurfaceNonNt4 *self);
void *CC_THISCALL S4R_GfxSurfaceNonNt4_SetSurface4(GfxSurfaceNonNt4 *self, void *surface);
void *CC_THISCALL S4R_GfxSurfaceNonNt4_GetBackBuffer(GfxSurfaceNonNt4 *self);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_SetClipper(GfxSurfaceNonNt4 *self, void *clipper);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_SetColorKey(GfxSurfaceNonNt4 *self, uint32_t flags, void *key);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_GetPixelFormat(GfxSurfaceNonNt4 *self, uint8_t *is555);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_GetBitDepth(GfxSurfaceNonNt4 *self, uint32_t *bits);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_GetSize(GfxSurfaceNonNt4 *self, uint32_t *width, uint32_t *height);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_ColorFill(GfxSurfaceNonNt4 *self, void *fx);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_FillRect(GfxSurfaceNonNt4 *self, int32_t left, int32_t top, int32_t right,
                                                   int32_t bottom, void *fx);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_GetDC(GfxSurfaceNonNt4 *self, void *hdc);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_ReleaseDC(GfxSurfaceNonNt4 *self, void *hdc);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_Lock(GfxSurfaceNonNt4 *self, uint32_t *pitch, void **bits, uint32_t unused);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_Unlock(GfxSurfaceNonNt4 *self);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_IsLost(GfxSurfaceNonNt4 *self);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_Restore(GfxSurfaceNonNt4 *self);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_Destroy(GfxSurfaceNonNt4 *self);
uint32_t CC_THISCALL S4R_GfxSurfaceNonNt4_CreateSurface(GfxSurfaceNonNt4 *self, void *ddObj, uint32_t width,
                                                        uint32_t height, uint8_t useVideoMemory, uint8_t wants3DDevice,
                                                        uint8_t isTexture, uint32_t pixelFormatKind,
                                                        uint8_t isPrimary, uint8_t wantsFlipChain,
                                                        uint8_t wantsBackBuffer);
void *CC_THISCALL S4R_GfxSurfaceNonNt4_GetWrapped(GfxSurfaceNonNt4 *self);
void *CC_THISCALL S4R_GfxSurfaceNonNt4_SetWrapped(GfxSurfaceNonNt4 *self, void *surface);

} /* namespace engine::gfxengine */

namespace engine {
/* 0x18C04450 (rebuilt, GfxSurfaceCreate.cpp): slot 0x2C of the non-NT4 vtable */
long CC_THISCALL S4R_GfxCreateSurface(void *self, void *ddObj, unsigned width, unsigned height,
                                      unsigned char useVideoMemory, unsigned char wants3DDevice,
                                      unsigned char isTexture, unsigned pixelFormatKind, unsigned char isPrimary,
                                      unsigned char wantsFlipChain, unsigned char wantsBackBuffer);
} /* namespace engine */

#endif

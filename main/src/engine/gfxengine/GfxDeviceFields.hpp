/*
 * GfxDeviceFields.hpp - GfxDeviceFields: the whole 0x76C-byte device object with every field that the constructor, the
 * destructor and the hardware init use. A view of GfxDevice (GfxDevice.hpp keeps most of these as reserved bytes, and
 * names +0x10 and +0x14 surface10 and surface14, which is not what the hardware init stores there).
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXDEVICEFIELDS_HPP
#define S4R_ENGINE_GFXENGINE_GFXDEVICEFIELDS_HPP

#include "engine/ScreenMode.hpp"
#include <stddef.h>
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/GfxViewport.hpp"

namespace engine::gfxengine {

struct GfxDeviceFields {
    static constexpr uint32_t kLandscapeTextureCount = 44;
    static constexpr uint32_t kCacheCount = 0xB4;

    static GfxDeviceFields *Of(GfxDevice *device) { return reinterpret_cast<GfxDeviceFields *>(device); }

    void *vertices;                   /* +0x000 the landscape vertex buffer (heap block) */
    void *dd;                         /* +0x004 */
    void *primaryClipper;             /* +0x008 */
    void *clipper2;                   /* +0x00C */
    uint32_t unused10;                /* +0x010 the original's IDirect3D7 */
    opengl::TriangleRenderer *landscapeRenderer; /* +0x014 */
    opengl::TriangleRenderer *objectRenderer;    /* +0x018 */
    GfxViewport viewport;             /* +0x01C */
    uint8_t reserved2C[8];            /* +0x02C the original's depth range */
    void *renderTarget;               /* +0x034 */
    GfxSurface *landscapeSurface;     /* +0x038 */
    GfxSurface *finalRenderSurface;   /* +0x03C */
    GfxSurface *testSurface;          /* +0x040 */
    GfxSurface *primarySurface;       /* +0x044 */
    GfxSurface *landscapeTextures[kLandscapeTextureCount]; /* +0x048 */
    GfxSurface *objectTextures[2];    /* +0x0F8 */
    GfxSurface *objectTexturesSystem[2]; /* +0x100 */
    GfxSurface *minimapSurface;       /* +0x108 */
    GfxSurface *minimapAreaSurface;   /* +0x10C */
    GfxSurface *surfaces110[14];      /* +0x110 (made by 0x18C07E00; the first is blitted by GfxFramePresenter) */
    GfxSurface *moveCursorSurface;    /* +0x148 */
    GfxSurface *zoomCursorSurface;    /* +0x14C */
    void *cacheSurfaces[kCacheCount]; /* +0x150 IDirectDrawSurface7 */
    uint32_t cacheCount;              /* +0x420 */
    void *cacheManagers[kCacheCount]; /* +0x424 GfxCacheManager */
    uint8_t initFlag6F4;              /* +0x6F4 */
    uint8_t initFlag6F5;              /* +0x6F5 */
    uint8_t resolutionPossible[engine::ScreenMode::kCount];    /* +0x6F6 */
    uint8_t flag6FB;                  /* +0x6FB */
    void *pictureManagers[2];         /* +0x6FC 0x9A4 bytes each; they begin with a GfxCacheManager */
    uint32_t unknown704;              /* +0x704 */
    uint32_t unknown708;              /* +0x708 */
    uint32_t unknown70C;              /* +0x70C */
    uint32_t unknown710;              /* +0x710 not set by the constructor */
    uint32_t unknown714;              /* +0x714 2000 after construction */
    uint8_t renderingStopped;         /* +0x718 */
    uint8_t textureHq;                /* +0x719 */
    uint8_t flipPrimary;              /* +0x71A the fullscreen primary surface flag */
    uint8_t flipPending;              /* +0x71B a frame waits for the flip */
    uint8_t moveCursor[0x28];         /* +0x71C GfxCursor */
    uint8_t zoomCursor[0x28];         /* +0x744 GfxCursor */
};

static_assert(offsetof(GfxDeviceFields, viewport) == 0x1C, "viewport");
static_assert(offsetof(GfxDeviceFields, renderTarget) == 0x34, "renderTarget");
static_assert(offsetof(GfxDeviceFields, landscapeTextures) == 0x48, "landscapeTextures");
static_assert(offsetof(GfxDeviceFields, objectTextures) == 0xF8, "objectTextures");
static_assert(offsetof(GfxDeviceFields, surfaces110) == 0x110, "surfaces110");
static_assert(offsetof(GfxDeviceFields, cacheSurfaces) == 0x150, "cacheSurfaces");
static_assert(offsetof(GfxDeviceFields, cacheCount) == 0x420, "cacheCount");
static_assert(offsetof(GfxDeviceFields, cacheManagers) == 0x424, "cacheManagers");
static_assert(offsetof(GfxDeviceFields, initFlag6F4) == 0x6F4, "initFlag6F4");
static_assert(offsetof(GfxDeviceFields, pictureManagers) == 0x6FC, "pictureManagers");
static_assert(offsetof(GfxDeviceFields, unknown714) == 0x714, "unknown714");
static_assert(offsetof(GfxDeviceFields, moveCursor) == 0x71C, "moveCursor");
static_assert(sizeof(GfxDeviceFields) == sizeof(GfxDevice), "GfxDeviceFields covers GfxDevice");

} // namespace engine::gfxengine

#endif

/*
 * GfxCacheManager.hpp - GfxCacheManager: the 0x824-byte object of one cache texture. The hardware init makes one per
 * cache surface ("GFX ENGINE: Out of memory while creating CacheManager"); the 0x9A4-byte "PictureManager" objects use
 * the same constructor 0x18C034D0 (rebuilt) and begin with this layout. Fields that only the constructor touches are
 * named after their offsets.
 *
 * Rebuilt here (thiscall unless noted): 0x18C035A0 CloseSurface0, 0x18C035B0 BltStrips, 0x18C03740 AddEntry,
 * 0x18C03D40 ClearEntries, 0x18C03D60 CheckSurfaces, 0x18C041D0 LockSurface0, 0x18C04250 LockSurface4,
 * 0x18C042D0 UnlockSurface0, 0x18C04330 UnlockSurface4, 0x18C04360 FindKey, 0x18C04310 UpdateTextureScale (cdecl).
 * The names of the methods are guesses from what they do; the offsets are the original's.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXCACHEMANAGER_HPP
#define S4R_ENGINE_GFXENGINE_GFXCACHEMANAGER_HPP

#include "engine/gfxengine/GfxCacheVertex.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include <stddef.h>
#include <windows.h>
#include "msvc6.h"

namespace engine::gfxengine::opengl {
class TriangleRenderer;
}

namespace engine::gfxengine {

struct GfxCacheManager {
    /* the rectangle of an entry (AddEntry): 16-bit corners, 8 bytes per entry */
    struct Rect16 {
        uint16_t x0;
        uint16_t y0;
        uint16_t x1;
        uint16_t y1;
    };
    /* two floats per entry (AddEntry), 8 bytes per entry */
    struct FloatPair {
        float first;
        float second;
    };

    static constexpr int kVertexCount = 0x240;
    static constexpr int kCoordinateCount = 512;
    static constexpr uint32_t kEntryCount = 0x60;       /* entries per manager (AddEntry refuses more) */
    static constexpr int32_t kTextureSize = 0x200;      /* the 512 x 512 texels of one cache texture */
    static constexpr uint32_t kKeyTableOffset = 0x824;  /* FindKey reads its keys here, past the 0x824 bytes above */
    static constexpr uint32_t kDdErrSurfaceLost = 0x887601C2;
    static constexpr uint32_t kDdErrWasStillDrawing = 0x8876021C;
    static constexpr uint32_t kDdErrSurfaceBusy = 0x887601AE;
    /* 0x18C3B798: the vertex buffer of AddRecord; the constructor presets z, rhw and the colour of every vertex */
    static inline GfxCacheVertex s_vertices[kVertexCount] = {};
    /* 0x18C3FF9C: i / 512 + 1 / 1024, the texture coordinate of texel i */
    static inline float s_coordinates[kCoordinateCount] = {};
    /* 0x18C3319C: the float factor that UpdateTextureScale multiplies with ScaleBase (the name is a GUESS) */
    static const float &TextureScaleConstant() { return constants::kScale165; }
    /* 0x18C3FF98: the rounded texture scale that UpdateTextureScale stores (the name is a GUESS) */
    static uint32_t &TextureScaleResult() { static uint32_t value = {}; return value; }

    void *surface0;            /* +0x000 the second constructor argument (unlocked by 0x18C042D0) */
    void *surface4;            /* +0x004 the first constructor argument (unlocked by 0x18C04330) */
    opengl::TriangleRenderer *renderer; /* +0x008 the object renderer */
    uint32_t shelfX;           /* +0x00C x of the next entry on the current shelf (AddEntry) */
    uint32_t shelfY;           /* +0x010 y of the current shelf (AddEntry) */
    uint32_t extentX;          /* +0x014 right edge of the used area (AddEntry) */
    uint32_t extentY;          /* +0x018 bottom edge of the used area; the next shelf starts here (AddEntry) */
    Rect16 rects[kEntryCount]; /* +0x01C the rectangle of each entry */
    FloatPair pairs[kEntryCount]; /* +0x31C two floats of each entry */
    uint32_t keys[kEntryCount];   /* +0x61C the key of each entry */
    uint8_t flags[kEntryCount];   /* +0x79C the flag byte of each entry */
    uint32_t keyCount;         /* +0x7FC the count of the entries; FindKey searches the keys at kKeyTableOffset */
    POINT uploadPoint;         /* +0x800 where CheckSurfaces copies to in surface4: (0, 0) */
    RECT uploadRect;           /* +0x808 the part of surface0 it copies: from (0, 0) to the extents; 0x1FF after
                                * construction */
    uint8_t surface0Locked;    /* +0x818 */
    uint8_t surface4Locked;    /* +0x819 */
    uint8_t unknown81A[2];
    uint32_t lockedSurface;    /* +0x81C the bits of the locked surface (LockSurface0/4) */
    uint32_t lockedPitch;      /* +0x820 the pitch of the locked surface (LockSurface0/4) */

    /* 0x18C034D0: returns this */
    GfxCacheManager *Construct(void *first, void *second, opengl::TriangleRenderer *objectRenderer);

    /* 0x18C035A0 (guess name): while surface0 is locked it returns the lock byte; otherwise it unlocks it (UnlockSurface0) */
    uint32_t CloseSurface0();
    /* 0x18C035B0, ret 0x18: blits the strips of entry `index` from surface0 with the DDBLTFX of `fxSet` (guess name) */
    uint32_t BltStrips(int32_t index, int32_t topHeight, int32_t bottomHeight, int32_t leftWidth, int32_t rightWidth,
                       uint8_t fxSet);
    /* 0x18C03740, ret 0x20: adds an entry on the shelf layout (guess name); writes the position of the entry */
    uint32_t AddEntry(float a1, float a2, int32_t width, int32_t height, uint32_t key, uint8_t flag, uint32_t *outX,
                      uint32_t *outY);
    /* 0x18C03D40: resets the shelf layout and the entry count (guess name); returns 0 */
    uint32_t ClearEntries();
    /* 0x18C03DF0, ret 0x1C: draws record `index` as a quad of two triangles and, with a fraction, a strip below it; x and
     * y are the screen offset and top; `fraction` is an 8.8 part of the height (0xFF draws nothing); `inset` shrinks the
     * record by one texel; returns 0, or an error code of the draw (guess name) */
    uint32_t AddRecord(int32_t index, float x, float y, uint32_t color, uint8_t flagD, uint32_t fraction, uint8_t inset);
    /* the drawing of AddRecord for an entry at `rect` of the texture the renderer has; `coords` gives the texture
     * coordinate of each texel */
    static uint32_t DrawEntry(opengl::TriangleRenderer &renderer, const Rect16 &rect, const float *coords, float x,
                              float y, uint32_t color, uint8_t flagD, uint32_t fraction, uint8_t inset);
    /* 0x18C03D60, ret 4: copies the used part of surface0 to surface4; when surface4 is lost it restores it (guess name) */
    uint32_t CheckSurfaces(uint32_t *outHr);
    /* 0x18C041D0, ret 8: locks surface0 (DDLOCK 0x21) and returns its pitch and bits */
    uint32_t LockSurface0(uint32_t *pitch, uint32_t *surface);
    /* 0x18C04250, ret 8: locks surface4 (DDLOCK 0x21) and returns its pitch and bits */
    uint32_t LockSurface4(uint32_t *pitch, uint32_t *surface);
    /* 0x18C042D0: unlocks surface0 when it is locked */
    uint32_t UnlockSurface0();
    /* 0x18C04330: unlocks surface4 when it is locked */
    uint32_t UnlockSurface4();
    /* 0x18C04360, ret 4: index of `key` among the keys at kKeyTableOffset, or -1 */
    uint32_t FindKey(uint32_t key);
    /* 0x18C04310 (cdecl, no arguments): stores round(0x18C3319C * 0x18C31138) at 0x18C3FF98 and returns it */
    static uint32_t UpdateTextureScale();
};

static_assert(sizeof(GfxCacheManager::Rect16) == 8, "Rect16");
static_assert(sizeof(GfxCacheManager::FloatPair) == 8, "FloatPair");
static_assert(offsetof(GfxCacheManager, rects) == 0x01C, "rects");
static_assert(offsetof(GfxCacheManager, pairs) == 0x31C, "pairs");
static_assert(offsetof(GfxCacheManager, keys) == 0x61C, "keys");
static_assert(offsetof(GfxCacheManager, flags) == 0x79C, "flags");
static_assert(offsetof(GfxCacheManager, keyCount) == 0x7FC, "keyCount");
static_assert(offsetof(GfxCacheManager, uploadPoint) == 0x800, "uploadPoint");
static_assert(offsetof(GfxCacheManager, uploadRect) == 0x808, "uploadRect");
static_assert(offsetof(GfxCacheManager, surface0Locked) == 0x818, "surface0Locked");
static_assert(offsetof(GfxCacheManager, lockedSurface) == 0x81C, "lockedSurface");
static_assert(sizeof(GfxCacheManager) == 0x824, "GfxCacheManager size (operator new(0x824))");

/* hook entries (thiscall unless noted; the ret N of each original is its parameter count) */
GfxCacheManager *CC_THISCALL S4R_GfxCacheManager_Construct(GfxCacheManager *self, void *first, void *second,
                                                           opengl::TriangleRenderer *renderer);
uint32_t CC_THISCALL S4R_GfxCacheManager_CloseSurface0(GfxCacheManager *self);
uint32_t CC_THISCALL S4R_GfxCacheManager_BltStrips(GfxCacheManager *self, int32_t index, int32_t topHeight,
                                                   int32_t bottomHeight, int32_t leftWidth, int32_t rightWidth,
                                                   uint8_t fxSet);
uint32_t CC_THISCALL S4R_GfxCacheManager_AddEntry(GfxCacheManager *self, float a1, float a2, int32_t width,
                                                  int32_t height, uint32_t key, uint8_t flag, uint32_t *outX,
                                                  uint32_t *outY);
uint32_t CC_THISCALL S4R_GfxCacheManager_ClearEntries(GfxCacheManager *self);
uint32_t CC_THISCALL S4R_GfxCacheManager_AddRecord(GfxCacheManager *self, int32_t index, float x, float y, uint32_t color,
                                                   uint8_t flagD, uint32_t fraction, uint8_t inset);
uint32_t CC_THISCALL S4R_GfxCacheManager_CheckSurfaces(GfxCacheManager *self, uint32_t *outHr);
uint32_t CC_THISCALL S4R_GfxCacheManager_LockSurface0(GfxCacheManager *self, uint32_t *pitch, uint32_t *surface);
uint32_t CC_THISCALL S4R_GfxCacheManager_LockSurface4(GfxCacheManager *self, uint32_t *pitch, uint32_t *surface);
uint32_t CC_THISCALL S4R_GfxCacheManager_UnlockSurface0(GfxCacheManager *self);
uint32_t CC_THISCALL S4R_GfxCacheManager_UnlockSurface4(GfxCacheManager *self);
uint32_t CC_THISCALL S4R_GfxCacheManager_FindKey(GfxCacheManager *self, uint32_t key);
uint32_t CC_CDECL S4R_GfxCacheManager_UpdateTextureScale();

} // namespace engine::gfxengine

#endif

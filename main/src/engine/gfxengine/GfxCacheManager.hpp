/*
 * GfxCacheManager.hpp - GfxCacheManager: the 0x824-byte object of one cache texture. The hardware init makes one per
 * cache surface ("GFX ENGINE: Out of memory while creating CacheManager"); the 0x9A4-byte "PictureManager" objects use
 * the same constructor 0x18C034D0 (rebuilt) and begin with this layout. Fields that only the constructor touches are
 * named after their offsets.
 */
#ifndef S4R_ENGINE_GFXENGINE_GFXCACHEMANAGER_HPP
#define S4R_ENGINE_GFXENGINE_GFXCACHEMANAGER_HPP

#include <stddef.h>
#include "msvc6.h"

namespace engine::gfxengine {

struct GfxCacheManager {
    /* a record of the table at 0x18C3B7A0 that the constructor resets (0x240 records of 0x20 bytes) */
    struct Record3B7A0 {
        float f00;
        float f04;
        uint32_t u08;
        uint8_t unknown0C[0x20 - 0x0C];
    };
    static constexpr int kRecordCount = 0x240;
    static constexpr int kCoordinateCount = 512;
    static Record3B7A0 *Records() { return &GAME_VAR(Record3B7A0, 0x18C3B7A0); }
    static float *Coordinates() { return &GAME_VAR(float, 0x18C3FF9C); }   /* i / 512 + 1 / 1024 */

    void *surface0;            /* +0x000 the second constructor argument (unlocked by 0x18C042D0) */
    void *surface4;            /* +0x004 the first constructor argument (unlocked by 0x18C04330) */
    void *device;              /* +0x008 the object render device */
    uint32_t unknown0C;
    uint32_t unknown10;
    uint32_t unknown14;
    uint32_t unknown18;
    uint8_t unknown01C[0x7FC - 0x1C];
    uint32_t keyCount;         /* +0x7FC the count of the keys that 0x18C04360 searches */
    uint32_t unknown800;
    uint32_t unknown804;
    uint32_t unknown808;
    uint32_t unknown80C;
    uint32_t unknown810;       /* 0x1FF after construction */
    uint32_t unknown814;       /* 0x1FF after construction */
    uint8_t surface0Locked;    /* +0x818 */
    uint8_t surface4Locked;    /* +0x819 */
    uint8_t unknown81A[2];
    uint32_t unknown81C;
    uint32_t unknown820;

    /* 0x18C034D0: returns this */
    GfxCacheManager *Construct(void *first, void *second, void *renderDevice);
};

static_assert(sizeof(GfxCacheManager::Record3B7A0) == 0x20, "Record3B7A0");
static_assert(offsetof(GfxCacheManager, keyCount) == 0x7FC, "keyCount");
static_assert(offsetof(GfxCacheManager, surface0Locked) == 0x818, "surface0Locked");
static_assert(offsetof(GfxCacheManager, unknown81C) == 0x81C, "unknown81C");
static_assert(sizeof(GfxCacheManager) == 0x824, "GfxCacheManager size (operator new(0x824))");

/* hook entry of 0x18C034D0 (thiscall, ret 0xC) */
GfxCacheManager *CC_THISCALL S4R_GfxCacheManager_Construct(GfxCacheManager *self, void *first, void *second,
                                                           void *renderDevice);

} // namespace engine::gfxengine

#endif

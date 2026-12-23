/*
 * GfxCacheManager.cpp - 0x18C034D0 (rebuilt).
 */
#include "s4.h"
#include "engine/gfxengine/GfxCacheManager.hpp"

namespace engine::gfxengine {

GfxCacheManager *GfxCacheManager::Construct(void *first, void *second, void *renderDevice)
{
    surface4 = first;
    device = renderDevice;
    surface0 = second;
    unknown810 = 0x1FF;
    unknown814 = 0x1FF;
    unknown10 = 0;
    unknown0C = 0;
    unknown18 = 0;
    unknown14 = 0;
    keyCount = 0;
    surface4Locked = 0;
    surface0Locked = 0;
    unknown81C = 0;
    unknown820 = 0;
    unknown80C = 0;
    unknown808 = 0;
    unknown800 = 0;
    unknown804 = 0;

    Record3B7A0 *records = Records();
    for (int i = 0; i < kRecordCount; i++) {
        records[i].u08 = 0x00FFFFFF;
        records[i].f00 = 0.5f;
        records[i].f04 = 0.5f;
    }
    float *coordinates = Coordinates();
    for (int i = 0; i < kCoordinateCount; i++)
        coordinates[i] = static_cast<float>(i) * (1.0f / 512.0f) + (1.0f / 1024.0f); /* exact in any precision */
    return this;
}

GfxCacheManager *CC_THISCALL S4R_GfxCacheManager_Construct(GfxCacheManager *self, void *first, void *second,
                                                           void *renderDevice)
{
    return self->Construct(first, second, renderDevice);
}

} // namespace engine::gfxengine

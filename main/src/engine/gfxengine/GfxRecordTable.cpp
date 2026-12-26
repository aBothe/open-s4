/*
 * GfxRecordTable.cpp - 0x18C0C510 (rebuilt).
 */
#include "s4.h"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/GfxDeviceFields.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxRecordTable.hpp"
#include "engine/gfxengine/GfxSpriteAtlas.hpp"
#include "engine/gfxengine/CameraViewState.hpp"
#include "engine/gfxengine/opengl/hardware/TriangleRenderer.hpp"

namespace engine::gfxengine {

namespace {

constexpr uint8_t kFlagDPointBit = 0x08;           /* flagD: the point filter for the record */
constexpr uint8_t kFlagDPictureBit = 0x10;         /* flagD: the record goes to a picture manager */
constexpr uint8_t kFlagDSlowBit = 0x40;            /* flagD: with the size test below */

/* 0x18C03DF0 on a cache manager: the arguments in the order of the listing's call; p2 and p3 are float bits */
void AddRecordToManager(void *manager, uint32_t p1, uint32_t p2, uint32_t p3, uint32_t p4, uint32_t p5, uint32_t p6,
                        uint32_t p7)
{
    static_cast<GfxCacheManager *>(manager)->AddRecord(static_cast<int32_t>(p1), __builtin_bit_cast(float, p2),
        __builtin_bit_cast(float, p3), p4, static_cast<uint8_t>(p5), p6, static_cast<uint8_t>(p7));
}

} /* namespace */

void GfxRecordTable::Append(uint32_t a0, uint32_t a1, uint32_t a2, uint8_t a3, uint8_t a4, uint8_t a5, uint8_t a6,
                            uint8_t a7)
{
    int32_t index = Count();
    GfxRecord &record = Table()[index];
    record.x = a0;
    record.y = a1;
    record.z = a2;
    record.flagA = a3;
    record.flagB = a4;
    record.flagC = a7;
    record.flagD = uint8_t(a5 | a6);

    ++index;
    Count() = index;
    if (index < kCapacity)
        return;
    Flush();
}

void GfxRecordTable::AppendAtlas(uint32_t color, uint32_t x, uint32_t y, int32_t entry, uint8_t flagD, uint8_t fraction)
{
    s_atlasEntries[Count()] = static_cast<uint16_t>(entry);
    Append(color, x, y, kAtlasManager, 0, flagD, 0, fraction);
}

/* 0x18C0C320 */
void GfxRecordTable::Flush()
{
    GfxDeviceFields *device = GfxDeviceFields::Of(GfxDevice::Current());
    GfxCacheManager *pictureA = static_cast<GfxCacheManager *>(device->pictureManagers[0]);
    GfxCacheManager *pictureB = static_cast<GfxCacheManager *>(device->pictureManagers[1]);

    /* both managers check their surfaces first (the results are not used) */
    uint32_t hrA = 0, hrB = 0;
    pictureA->CheckSurfaces(&hrA);
    pictureB->CheckSurfaces(&hrB);

    /* the texture filter of the object renderer: linear when the configuration has filtering, else point */
    const bool linear = RenderConfig().Has(GraphicsFlags::TextureFiltering);
    device->objectRenderer->SetLinearFilter(linear);

    /* not in the original, which draws record by record: records of one cache texture and filter go out together */
    device->objectRenderer->BeginBatch();

    uint32_t pointSet = 0; /* the filter state the loop has set last: 1 point, 0 linear */
    for (int32_t i = 0; i < Count(); ++i) {
        const GfxRecord &record = Table()[i];
        const uint8_t flagD = record.flagD;
        const uint32_t pointBit = flagD & kFlagDPointBit;
        if (pointSet != pointBit) {
            if (pointBit != 0) {
                device->objectRenderer->SetLinearFilter(false);
                pointSet = 1;
            } else if (linear) {
                device->objectRenderer->SetLinearFilter(true);
                pointSet = 0;
            }
        }

        if ((flagD & kFlagDPictureBit) != 0) {
            /* the flag argument is 1 when float 0x18C39060 < float 0x18C331BC and flagD has 0x40; the compare is written
             * as !(A >= B), which is true for an unordered pair as the original's fcomp is */
            const bool smaller = !(CameraViewState::TriangleScale() >= PictureSizeLimit());
            const uint32_t slow = (smaller && (flagD & kFlagDSlowBit) != 0) ? 1 : 0;
            if (record.flagA == kAtlasManager) {
                GfxSpriteAtlas &atlas = GfxSpriteAtlas::Instance();
                device->objectRenderer->SetImage(atlas.Image(), atlas.Pixels());
                GfxCacheManager::DrawEntry(*device->objectRenderer, atlas.Rect(s_atlasEntries[i]), atlas.Coordinates(),
                                           __builtin_bit_cast(float, record.y), __builtin_bit_cast(float, record.z),
                                           record.x, flagD, record.flagC, static_cast<uint8_t>(slow));
                continue;
            }
            void *manager = device->pictureManagers[record.flagA];
            AddRecordToManager(manager, record.flagB, record.y, record.z, record.x, flagD, record.flagC, slow);
        } else {
            void *manager = device->cacheManagers[record.flagA];
            AddRecordToManager(manager, record.flagB, record.y, record.z, record.x, flagD, 0, 0);
        }
    }

    device->objectRenderer->EndBatch();

    pictureA->ClearEntries();
    pictureB->ClearEntries();
    FlushedFlag() = 0;
    Count() = 0;
}

void CC_CDECL S4R_GfxRecordTable_Flush()
{
    GfxRecordTable::Flush();
}

uint32_t GfxRecordTable::Clear()
{
    FlushedFlag() = 0;
    Count() = 0;
    return 0; /* the original's xor eax, eax: the return value stays in eax */
}

uint32_t CC_CDECL S4R_GfxRecordTable_Clear()
{
    return GfxRecordTable::Clear();
}

void CC_CDECL S4R_GfxRecordTable_Append(uint32_t a0, uint32_t a1, uint32_t a2, uint8_t a3, uint8_t a4, uint8_t a5,
                                        uint8_t a6, uint8_t a7)
{
    GfxRecordTable::Append(a0, a1, a2, a3, a4, a5, a6, a7);
    S4R_NO_TAIL_JUMP();
}

} // namespace engine::gfxengine

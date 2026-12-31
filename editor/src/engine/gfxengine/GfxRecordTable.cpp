/*
 * GfxRecordTable.cpp - 0x18C0C510 (rebuilt).
 */
#include "engine/EditorEngineSupport.hpp"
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

/* 0x18C03DF0 on a cache manager: the arguments in the order of the listing's call; xBits and yBits are float bits */
void AddRecordToManager(void *manager, uint32_t recordId, uint32_t xBits, uint32_t yBits, uint32_t colour, uint32_t flagD, uint32_t fraction,
                        uint32_t slowFlag)
{
    static_cast<GfxCacheManager *>(manager)->AddRecord(static_cast<int32_t>(recordId), __builtin_bit_cast(float, xBits),
        __builtin_bit_cast(float, yBits), colour, static_cast<uint8_t>(flagD), fraction, static_cast<uint8_t>(slowFlag));
}

} /* namespace */

void GfxRecordTable::Append(uint32_t colour, uint32_t xBits, uint32_t yBits, uint8_t managerIndex, uint8_t recordId, uint8_t flagDBits, uint8_t flagDExtraBits,
                            uint8_t fraction)
{
    int32_t index = Count();
    GfxRecord &record = Table()[index];
    record.x = colour;
    record.y = xBits;
    record.z = yBits;
    record.managerIndex = managerIndex;
    record.recordId = recordId;
    record.fraction = fraction;
    record.flags = uint8_t(flagDBits | flagDExtraBits);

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
        const uint8_t flagD = record.flags;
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
            if (record.managerIndex == kAtlasManager) {
                GfxSpriteAtlas &atlas = GfxSpriteAtlas::Instance();
                device->objectRenderer->SetImage(atlas.Image(), atlas.Pixels());
                GfxCacheManager::DrawEntry(*device->objectRenderer, atlas.Rect(s_atlasEntries[i]), atlas.Coordinates(),
                                           __builtin_bit_cast(float, record.y), __builtin_bit_cast(float, record.z),
                                           record.x, flagD, record.fraction, static_cast<uint8_t>(slow));
                continue;
            }
            void *manager = device->pictureManagers[record.managerIndex];
            AddRecordToManager(manager, record.recordId, record.y, record.z, record.x, flagD, record.fraction, slow);
        } else {
            void *manager = device->cacheManagers[record.managerIndex];
            AddRecordToManager(manager, record.recordId, record.y, record.z, record.x, flagD, 0, 0);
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

void CC_CDECL S4R_GfxRecordTable_Append(uint32_t colour, uint32_t xBits, uint32_t yBits, uint8_t managerIndex, uint8_t recordId, uint8_t flagDBits,
                                        uint8_t flagDExtraBits, uint8_t fraction)
{
    GfxRecordTable::Append(colour, xBits, yBits, managerIndex, recordId, flagDBits, flagDExtraBits, fraction);
    S4R_NO_TAIL_JUMP();
}

} // namespace engine::gfxengine

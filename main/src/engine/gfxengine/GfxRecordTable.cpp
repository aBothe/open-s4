/*
 * GfxRecordTable.cpp - 0x18C0C510 (rebuilt).
 */
#include "s4.h"
#include "engine/gfxengine/GfxCacheManager.hpp"
#include "engine/gfxengine/GfxDeviceFields.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxRecordTable.hpp"
#include "engine/gfxengine/CameraViewState.hpp"

namespace engine::gfxengine {

namespace {

constexpr uint32_t kStageMagFilter = 0x10;         /* D3DTSS_MAGFILTER */
constexpr uint32_t kStageMinFilter = 0x11;         /* D3DTSS_MINFILTER */
constexpr uint32_t kFilterPoint = 1;               /* D3DTEXF_POINT */
constexpr uint32_t kFilterLinear = 2;              /* D3DTEXF_LINEAR */
constexpr uint32_t kSlotSetTextureStageState = 0x94; /* IDirect3DDevice7::SetTextureStageState (stdcall) */
constexpr uint8_t kFlagDPointBit = 0x08;           /* flagD: the point filter for the record */
constexpr uint8_t kFlagDPictureBit = 0x10;         /* flagD: the record goes to a picture manager */
constexpr uint8_t kFlagDSlowBit = 0x40;            /* flagD: with the size test below */
constexpr uint32_t kCacheManagerAddRecord = 0x18C03DF0; /* GfxCacheManager, thiscall, ret 0x1C (not rebuilt) */

/* the texture stage 0 state of the object device (IDirect3DDevice7 is the object pushed first: stdcall) */
void SetStageState(void *objectDevice, uint32_t state, uint32_t value)
{
    void **vtable = *static_cast<void ***>(objectDevice);
    reinterpret_cast<uint32_t(CC_STDCALL *)(void *, uint32_t, uint32_t, uint32_t)>(
        vtable[kSlotSetTextureStageState / sizeof(void *)])(objectDevice, 0, state, value);
}

/* 0x18C03DF0 on a cache manager (thiscall; the seven arguments in the order the caller pushes them, p1 last) */
void AddRecordToManager(void *manager, uint32_t p1, uint32_t p2, uint32_t p3, uint32_t p4, uint32_t p5, uint32_t p6,
                        uint32_t p7)
{
    reinterpret_cast<void(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
        kCacheManagerAddRecord)(manager, p1, p2, p3, p4, p5, p6, p7);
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

    /* the texture filters of the object device: linear when the configuration has filtering, else point */
    const bool linear = (RenderConfig().flags & GFX_CFG_FILTERING) != 0;
    const uint32_t filter = linear ? kFilterLinear : kFilterPoint;
    SetStageState(device->objectDevice, kStageMagFilter, filter);
    SetStageState(device->objectDevice, kStageMinFilter, filter);

    uint32_t pointSet = 0; /* the filter state the loop has set last: 1 point, 0 linear */
    for (int32_t i = 0; i < Count(); ++i) {
        const GfxRecord &record = Table()[i];
        const uint8_t flagD = record.flagD;
        const uint32_t pointBit = flagD & kFlagDPointBit;
        if (pointSet != pointBit) {
            if (pointBit != 0) {
                SetStageState(device->objectDevice, kStageMagFilter, kFilterPoint);
                SetStageState(device->objectDevice, kStageMinFilter, kFilterPoint);
                pointSet = 1;
            } else if (linear) {
                SetStageState(device->objectDevice, kStageMagFilter, kFilterLinear);
                SetStageState(device->objectDevice, kStageMinFilter, kFilterLinear);
                pointSet = 0;
            }
        }

        if ((flagD & kFlagDPictureBit) != 0) {
            /* the flag argument is 1 when float 0x18C39060 < float 0x18C331BC and flagD has 0x40; the compare is written
             * as !(A >= B), which is true for an unordered pair as the original's fcomp is */
            const bool smaller = !(CameraViewState::TriangleScale() >= GAME_VAR(float, 0x18C331BC));
            const uint32_t slow = (smaller && (flagD & kFlagDSlowBit) != 0) ? 1 : 0;
            void *manager = device->pictureManagers[record.flagA];
            AddRecordToManager(manager, record.flagB, record.y, record.z, record.x, flagD, record.flagC, slow);
        } else {
            void *manager = device->cacheManagers[record.flagA];
            AddRecordToManager(manager, record.flagB, record.y, record.z, record.x, flagD, 0, 0);
        }
    }

    pictureA->ClearEntries();
    pictureB->ClearEntries();
    GAME_VAR(uint8_t, 0x18C60F04) = 0;
    Count() = 0;
}

void CC_CDECL S4R_GfxRecordTable_Flush()
{
    GfxRecordTable::Flush();
}

uint32_t GfxRecordTable::Clear()
{
    GAME_VAR(uint8_t, 0x18C60F04) = 0;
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

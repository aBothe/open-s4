/**
 * @file EcoSectorKeyScan.cpp
 * @brief game::ecosector::FindSectorIdByKey (0x5098F0, cdecl; see EcoSectorKeyScan.hpp). The name is a guess.
 */

#include "game/map/CTilingState.hpp"
#include "s4.h"
#include "game/ecosector/EcoSectorKeyScan.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/CellIndex.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"

namespace game::ecosector {

namespace {
/* the sector pointers at 0x7798A4 (one per id; the registry's count is CEcoSectorManager::count, at 0x779898) */
const uint32_t kSectorTableAddr = reinterpret_cast<uintptr_t>(game::ecosector::CEcoSectorManager::Instance().slots);
/* the sector ids are below this (the table's bound: 4 * id + 0x14 below 0x10014) */
constexpr uint32_t kSectorIdLimit = 0x4000u;
/* the tiling object's vtable slot of PositionOfEcoSector (0x522DF0), by its byte offset 0x2C */
constexpr uint32_t kTilingPositionSlotOffset = 0x2Cu;
/* the 20-byte records at 0x9040FC; table A (the tile id grid of pass 0, at 0x9A4124) is CTiling::TileIdGrid(0) */
uint8_t *const kRecordBase = ::game::map::CTilingState::Instance().records + 4; /* 0x9040FC */
constexpr uint32_t kRecordSize = 20u;

using TilingPositionFn = uint32_t(CC_THISCALL *)(void *self, uint32_t sectorId);
} // namespace

int FindSectorIdByKey(unsigned key, int prev)
{
    const int count = game::ecosector::CEcoSectorManager::Instance().count;
    if (prev == 0 || prev >= count) {
        return 0;
    }
    int id = prev > 0 ? prev + 1 : 1;
    if (id > count) {
        return 0;
    }

    for (; id <= count; ++id) {
        if (static_cast<uint32_t>(id) >= kSectorIdLimit) {
            continue;
        }
        const void *const sector = reinterpret_cast<void *const *>(static_cast<uintptr_t>(kSectorTableAddr))[id];
        if (sector == nullptr) {
            continue;
        }

        /* the tiling object's slot 11 gives the packed position of the sector's tile */
        void *const tiling = game::map::CTiling::Current();
        void **const vtbl = *reinterpret_cast<void ***>(tiling);
        const uint32_t packed = reinterpret_cast<TilingPositionFn>(vtbl[kTilingPositionSlotOffset / sizeof(void *)])(
            tiling, static_cast<uint32_t>(id));

        const uint32_t stride = game::map::CellStride();
        const uint32_t cell = static_cast<uint32_t>(static_cast<int32_t>(packed) >> 16) * stride +
                              (packed & 0xFFFFu);
        const uint16_t word = game::map::CTiling::TileIdGrid(0)[cell];
        const uint32_t recordLow = *reinterpret_cast<const uint32_t *>(kRecordBase + kRecordSize * word) & 0xFFFFu;
        if (recordLow == static_cast<uint32_t>(key)) {
            return id;
        }
    }
    return 0;
}

} // namespace game::ecosector

/* the hook entry (cdecl) */
int CC_CDECL S4R_FindSectorIdByKey(unsigned key, int prev)
{
    return game::ecosector::FindSectorIdByKey(key, prev);
}

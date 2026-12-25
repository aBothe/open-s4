/**
 * @file EcoSectorKeyScan.cpp
 * @brief game::ecosector::FindSectorIdByKey (0x5098F0, cdecl; see EcoSectorKeyScan.hpp). The name is a guess.
 */

#include "s4.h"
#include "game/ecosector/EcoSectorKeyScan.hpp"
#include "game/map/CTiling.hpp"

namespace game::ecosector {

namespace {
/* the registry: the count (signed) at 0x779898; the sector pointers at 0x7798A4 (one per id) */
constexpr uint32_t kRegistryCountAddr = 0x00779898u;
constexpr uint32_t kSectorTableAddr = 0x007798A4u;
/* the sector ids are below this (the table's bound: 4 * id + 0x14 below 0x10014) */
constexpr uint32_t kSectorIdLimit = 0x4000u;
/* the tiling object's vtable slot of PositionOfEcoSector (0x522DF0), by its byte offset 0x2C */
constexpr uint32_t kTilingPositionSlotOffset = 0x2Cu;
/* the cell stride of the eco sector cells (a dword at 0x7D8948) and the map width used by the cell words (0x6829A8 is not used here) */
constexpr uint32_t kCellStrideAddr = 0x007D8948u;
/* table A (a word per cell, pointer at 0x9A4124) and the 20-byte records at 0x9040FC */
constexpr uint32_t kTableAPointerAddr = 0x009A4124u;
constexpr uint32_t kRecordBase = 0x009040FCu;
constexpr uint32_t kRecordSize = 20u;

using TilingPositionFn = uint32_t(CC_THISCALL *)(void *self, uint32_t sectorId);
} // namespace

int FindSectorIdByKey(unsigned key, int prev)
{
    const int count = GAME_VAR(int32_t, kRegistryCountAddr);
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

        const int32_t stride = GAME_VAR(int32_t, kCellStrideAddr);
        const uint32_t cell = static_cast<uint32_t>(static_cast<int32_t>(packed) >> 16) * static_cast<uint32_t>(stride) +
                              (packed & 0xFFFFu);
        const uint16_t word = GAME_VAR(const uint16_t *, kTableAPointerAddr)[cell];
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

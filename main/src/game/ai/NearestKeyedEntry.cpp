/**
 * @file NearestKeyedEntry.cpp
 * @brief game::ai::FindNearestKeyedEntry (0x508BB0, cdecl; see NearestKeyedEntry.hpp). The name is a guess.
 */

#include "game/map/CTilingState.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/simulation/CObjectList.hpp"
#include "s4.h"
#include "game/ai/NearestKeyedEntry.hpp"
#include "game/ai/KeyedObjectEntry.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/Landscape.hpp"

namespace game::ai {

namespace {
/* the list head lookup (thiscall on this object; two stack arguments; ret 8) */
const auto kListHeadLookupAddr = &S4R_CBuildingLists_FirstObject; /* 0x426020 */
/* the object table (one pointer per id) */
/* the 20-byte records at 0x9040FC (table A, the tile id grid of pass 0, is CTiling::TileIdGrid(0)) */
uint8_t *const kRecordBase = ::game::map::CTilingState::Instance().records + 4; /* 0x9040FC */
constexpr uint32_t kRecordSize = 20u;
/* the distance bound: an entry must measure below it */
constexpr int32_t kDistanceBound = 0x4000;

using ListHeadLookupFn = uint32_t(CC_THISCALL *)(void *self, uint32_t listArgument, uint32_t listSecondArgument);
} // namespace

uint8_t FindNearestKeyedEntry(uint32_t listArgument, uint32_t listSecondArgument, uint32_t x, uint32_t y, uint32_t key, uint32_t *out)
{
    const uint32_t head = reinterpret_cast<ListHeadLookupFn>(kListHeadLookupAddr)(
        &game::buildings::CBuildingLists::Instance(), listArgument, listSecondArgument);

    uint32_t id = head;
    int32_t best = kDistanceBound;
    uint32_t bestId = 0;
    if (id != 0) {
        const int32_t width = game::map::Landscape::SizeGlobal();
        const uint16_t *tableA = game::map::CTiling::TileIdGrid(0);
        do {
            KeyedObjectEntry *const entry = reinterpret_cast<KeyedObjectEntry *const *>(game::simulation::CObjectList::Instance().entries)[id];

            /* the cell of the entry: y * width + x of its +0x4C position (signed high word) */
            const int32_t cellY = static_cast<int32_t>(entry->cell) >> 16;
            const uint32_t cell = static_cast<uint32_t>(cellY * width) + (entry->cell & 0xFFFFu);
            const uint16_t word = tableA[cell];
            const uint32_t recordLow = *reinterpret_cast<const uint32_t *>(kRecordBase + kRecordSize * word) & 0xFFFFu;
            if (recordLow == key) {
                const uint32_t anchorLow = entry->anchor & 0xFFFFu;
                const int32_t dx = static_cast<int32_t>(anchorLow - x);
                const int32_t dy = static_cast<int32_t>(anchorLow - y);
                const int32_t distance = game::map::HexDistance(dx, dy);
                if (distance < best) {
                    best = distance;
                    bestId = id;
                }
            }
            id = entry->nextId;
        } while (id != 0);
    }

    if (bestId == 0) {
        out[0] = 0;
        return 0;
    }

    KeyedObjectEntry *const winner = reinterpret_cast<KeyedObjectEntry *const *>(game::simulation::CObjectList::Instance().entries)[bestId];
    out[0] = bestId;
    out[1] = winner->anchor & 0xFFFFu;
    out[2] = static_cast<uint32_t>(static_cast<int32_t>(winner->anchor) >> 16);
    out[3] = winner->cell & 0xFFFFu;
    out[4] = static_cast<uint32_t>(static_cast<int32_t>(winner->cell) >> 16);
    out[5] = static_cast<uint32_t>(best);
    return 1;
}

} // namespace game::ai

/* the hook entry (cdecl) */
uint8_t CC_CDECL S4R_FindNearestKeyedEntry(uint32_t listArgument, uint32_t listSecondArgument, uint32_t x, uint32_t y, uint32_t key, uint32_t *out)
{
    return game::ai::FindNearestKeyedEntry(listArgument, listSecondArgument, x, y, key, out);
}

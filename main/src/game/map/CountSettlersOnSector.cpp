/* game/map/CountSettlersOnSector.cpp - see CountSettlersOnSector.hpp. Original: 0x51DBE0 (cdecl, seven stack arguments; plain ret).
   The original's frame is 0x0C bytes of locals; the lists are walked as zero-ended dword arrays. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/map/CountSettlersOnSector.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/TileRecord.hpp"
#include "game/simulation/CSettlers.hpp"

namespace game::map {

namespace {

/* the object table at 0x738A4C (one pointer per object id) and the offsets of a settler record */
const uintptr_t kObjectTableAddress = EXE_ADDRESS(0x00738A4C);
constexpr uintptr_t kObjectPositionOffset = 0x18;  /* dword: x low word, y high word */
constexpr uintptr_t kObjectNextIdOffset = 0x2A;    /* word: the next settler of the (player, kind) chain */

} // namespace

/* 0x51DBE0 (cdecl, seven stack arguments: x, y, radius, players, kinds, sector, limit; plain ret; returns eax).
   The loops are the original's: for each player, for each kind, the chain from Lookup(player, kind). The early exit at the
   limit returns the count; the exit at the end of the lists returns the count plus one. */
uint32_t CountSettlersOnSector(int32_t x, int32_t y, int32_t radius, const uint32_t *players, const uint32_t *kinds,
                               uint32_t sector, int32_t limit)
{
    int32_t count = 0;
    for (const uint32_t *playerEntry = players; *playerEntry != 0; ++playerEntry)
    {
        for (const uint32_t *kindEntry = kinds; *kindEntry != 0; ++kindEntry)
        {
            uint32_t objectId = game::simulation::CSettlers::Instance().Lookup(*playerEntry, *kindEntry);
            while (objectId != 0)
            {
                const uint8_t *const object = reinterpret_cast<const uint8_t *const *>(kObjectTableAddress)[objectId];
                const uint32_t position = *reinterpret_cast<const uint32_t *>(object + kObjectPositionOffset);
                const int32_t objectX = static_cast<int32_t>(position & 0xFFFFu);
                const int32_t objectY = static_cast<int32_t>(position) >> 16;
                if (HexDistance(objectX - x, objectY - y) <= radius)
                {
                    const Landscape landscape = Landscape::Get();
                    const uint32_t tileId = landscape.TerritoryIndex()[landscape.Size() * objectY + objectX];
                    if (static_cast<uint32_t>(TileRecord::At(tileId).Sector()) == sector)
                    {
                        ++count;
                        if (count >= limit)
                            return static_cast<uint32_t>(count);
                    }
                }
                objectId = *reinterpret_cast<const uint16_t *>(object + kObjectNextIdOffset);
            }
        }
    }
    return static_cast<uint32_t>(count) + 1u;
}

} // namespace game::map

/* hook entry: 0x51DBE0 (see game::map::CountSettlersOnSector) */
uint32_t CC_CDECL S4R_CountSettlersOnSector(int32_t x, int32_t y, int32_t radius, const uint32_t *players, const uint32_t *kinds,
                                            uint32_t sector, int32_t limit)
{
    const uint32_t result = game::map::CountSettlersOnSector(x, y, radius, players, kinds, sector, limit);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* game/map/CTiling_FloodEcoSectorTiles.cpp - CTiling::FloodEcoSectorTiles, the original at 0x5211B0 (cdecl, one stack argument: the seed
 * tile; plain ret; no result in eax that a caller reads, and no caller in the exe). The walk is the one of FloodEcoSectorCells
 * (0x521330) without the cell count: the queue starts with the seed; a dequeued tile whose bit in kVisitBits is set is skipped;
 * otherwise the bit is set and each linked tile (count byte at +0 of the list at record +0x10, words from +4) with the seed's eco
 * sector is queued without a visit test. The original's frame is 0x2000C bytes, the queue is its 0x8000 dwords; there is no bound
 * check, as in the original. The bits are not cleared here.
 */
#include "s4.h"
#include "game/map/CTiling.hpp"
#include "game/map/TileRecord.hpp"

namespace game::map {

/* 0x5211B0 (cdecl, one stack argument: the seed tile; plain ret). */
void CTiling::FloodEcoSectorTiles(uint32_t seed)
{
    uint32_t queue[0x8000];
    uint32_t head = 0;
    uint32_t tail = 1;
    queue[0] = seed;
    const uint32_t seedEco = TileRecord::At(seed).EcoSector();
    while (head != tail)
    {
        const uint32_t tile = queue[head];
        head += 1;
        uint32_t &visitWord = VisitWord(tile >> 5);
        const uint32_t bit = 1u << (tile & 31u);
        if ((visitWord & bit) != 0)
            continue;
        visitWord |= bit;
        const uint8_t *const links = TileRecord::At(tile).Links();
        const uint32_t count = links[0];
        for (uint32_t i = 0; i < count; ++i)
        {
            const uint32_t linked = *reinterpret_cast<const uint16_t *>(links + 4 + 2 * i);
            if (TileRecord::At(linked).EcoSector() == seedEco)
            {
                queue[tail] = linked;
                tail += 1;
            }
        }
    }
}

} // namespace game::map

/* hook entry: 0x5211B0 (see CTiling::FloodEcoSectorTiles) */
void CC_CDECL S4R_CTiling_FloodEcoSectorTiles(uint32_t seed)
{
    game::map::CTiling::FloodEcoSectorTiles(seed);
    S4R_NO_TAIL_JUMP();
}

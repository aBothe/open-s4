/**
 * @file CTiling_FloodSectorTiles.cpp
 * @brief CTiling::FloodSectorTiles (0x521270, cdecl, one stack argument: the seed tile; plain ret; name a guess)
 * @details
 *   The original's frame is 0x20008 bytes: the queue is a local array of 0x8000 entries with no bound check, as in
 *   FloodEcoSectorCells (0x521330) and FloodFlagClass (0x521030). The only callee is the stack probe (0x5B0250).
 *   No direct call, jump or absolute reference to 0x521270 exists in S4_Main.exe, so no caller reads eax: the result is void.
 */

#include "game/map/CTiling.hpp"
#include "game/map/TileRecord.hpp"

/* 0x521270 (cdecl, one stack argument: the seed tile; plain ret). The seed is queue[0] and its sector (the low word of the
 * record's +4) is the test for every linked tile. A dequeued tile whose bit in kVisitBits is set is skipped; otherwise the bit
 * is set and each linked tile (count byte at +0 of the list at record +0x10, words from +4) whose sector equals the seed's is
 * queued without a visit test. */
void game::map::CTiling::FloodSectorTiles(uint32_t seed)
{
    uint32_t queue[0x8000];
    uint32_t head = 0;
    uint32_t tail = 1;
    queue[0] = seed;
    const uint16_t seedSector = TileRecord::At(seed).Sector();
    while (head != tail) {
        const uint32_t tile = queue[head];
        head += 1;
        uint32_t &visitWord = VisitWord(tile >> 5);
        const uint32_t bit = 1u << (tile & 31u);
        if ((visitWord & bit) != 0)
            continue;
        visitWord |= bit;
        const uint8_t *const links = TileRecord::At(tile).Links();
        const uint32_t count = links[0];
        for (uint32_t i = 0; i < count; ++i) {
            const uint32_t linked = *reinterpret_cast<const uint16_t *>(links + 4 + 2 * i);
            if (TileRecord::At(linked).Sector() == seedSector) {
                queue[tail] = linked;
                tail += 1;
            }
        }
    }
}

/* 0x521270 hook (cdecl, one stack argument; plain ret) */
void CC_CDECL S4R_CTiling_FloodSectorTiles(uint32_t seed)
{
    game::map::CTiling::FloodSectorTiles(seed);
    S4R_NO_TAIL_JUMP();
}

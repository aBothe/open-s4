/*
 * CAINearbyCounts.cpp - the fill of the six nearby counts (0x51D380, cdecl, five stack arguments, ret 0).
 * The owner's team mask is the dword at 0x807700 + 4 * owner; the object list is CObjectList (0x738A4C), the cell lists
 * are the word heads at 0x9A4690 + 20 * block (block = y * 64 + x, from BlockList::Collect).
 */
#include "game/ai/AIMaskTables.hpp"
#include "s4.h"
#include "game/ai/taskforce/CAINearbyCounts.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/map/BlockList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::ai::taskforce {

/* 0x51D380 (cdecl, five stack arguments: out, x, y, radius, owner; ret 0). Counters (the original's stack slots):
 *   c[0] own, low nibble 3       c[1] own, other nibble (2, 4 or 5)
 *   c[2] allied, nibble 3        c[3] allied, other nibble
 *   c[4] enemy, nibble 3         c[5] enemy, other nibble
 * An object counts when its low nibble of +0x14 is 2 to 5 and its MapCellDistance to (x, y) is at most radius (signed).
 * Allied means the player's bit ((1 << player) >> 1) is in the owner's team mask. Own means the object's player (the high
 * nibble of +0x20) is the owner; own objects also count in c[0] or c[1]. */
void CAINearbyCounts::Fill(CAINearbyCounts *out, uint32_t x, uint32_t y, uint32_t radius, uint32_t owner)
{
    game::map::BlockList list;
    list.Collect(static_cast<int>(x), static_cast<int>(y), static_cast<int>(radius));

    const uint32_t mask = game::ai::AIMaskTables::PlayerMasks()[owner];
    int32_t c[6] = {0, 0, 0, 0, 0, 0};

    const int32_t blockCount = static_cast<int32_t>(list.count);
    for (int32_t k = 0; k < blockCount; ++k) {
        const uint32_t block = (static_cast<uint32_t>(list.cells[k].y) << 6) + static_cast<uint32_t>(list.cells[k].x);
        uint32_t oid = game::movement::WalkTables::CellLists()[5u * block].head;
        while (oid != 0) {
            const game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[oid];
            const game::simulation::ObjectClass nibble = obj->FlagClass();
            /* the test bl, 0x3C of the original: the nibble is 2 to 5 */
            if (((1u << static_cast<uint32_t>(nibble)) & 0x3Cu) != 0) {
                const game::map::MapPosition pos = obj->pos;
                const int32_t dx = static_cast<int32_t>(static_cast<uint32_t>(pos.X()) - x);
                const int32_t dy = static_cast<int32_t>(static_cast<uint32_t>(pos.Y()) - y);
                if (game::ai::MapCellDistance(dx, dy) <= static_cast<int32_t>(radius)) {
                    const uint32_t player = obj->Player();
                    const uint32_t playerBit = (1u << (player & 31u)) >> 1;
                    const bool allied = (playerBit & mask) != 0;
                    const int32_t other = nibble != game::simulation::ObjectClass::Bowman ? 1 : 0;   /* the nibble-3 bucket is the even one */
                    if (player == owner)
                        c[other] += 1;
                    c[2 + other + (allied ? 0 : 2)] += 1;
                }
            }
            oid = obj->hdr.nextId;
        }
    }

    out->ownNibble3 = c[0];
    out->own = c[1] + c[0];
    out->alliedNibble3 = c[2];
    out->allied = c[3] + c[2];
    out->enemyNibble3 = c[4];
    out->enemy = c[5] + c[4];
}

} /* namespace game::ai::taskforce */

void CC_CDECL S4R_CAINearbyCounts_Fill_51D380(game::ai::taskforce::CAINearbyCounts *out, uint32_t x, uint32_t y, uint32_t radius, uint32_t owner)
{
    game::ai::taskforce::CAINearbyCounts::Fill(out, x, y, radius, owner);
}

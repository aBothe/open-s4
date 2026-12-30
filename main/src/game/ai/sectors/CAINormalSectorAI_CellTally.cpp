/**
 * @file CAINormalSectorAI_CellTally.cpp
 * @brief CAINormalSectorAI::CellTally (0x5108A0, thiscall, two stack arguments; namespace game::ai::sectors).
 */
#include "s4.h"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/map/MapSector.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/astar/RangeTally.hpp"
#include "game/astar/WeightPolynomials.hpp"

namespace game::ai::sectors {

/* 0x5108A0 (thiscall, two stack arguments; ret 8): CellTally. The original's frame holds the two RangeTally out structs (the
   Count struct at the top and the CountLinked struct below it); the port keeps them as locals of the same size. The owner is
   the +0xC dword of the object at kSectorRef; the cell is (+0xFC << 16) + +0xF8. */
bool CAINormalSectorAI::CellTally(uint32_t id, uint32_t *out)
{
    const uint8_t *self = reinterpret_cast<const uint8_t *>(this);
    const uint32_t cell = (*reinterpret_cast<const uint32_t *>(self + 0xFC) << 16) + *reinterpret_cast<const uint32_t *>(self + 0xF8);
    const uint8_t *sectorRef = *reinterpret_cast<const uint8_t *const *>(self + kSectorRef);
    const uint32_t player = *reinterpret_cast<const uint32_t *>(sectorRef + 0xC);

    const uint32_t start = S4R_AIObjectTable_Dword4C_508AB0(id);
    const int32_t cost = static_cast<int32_t>(game::astar::FindPathCost(player, cell, start));
    if (cost <= 0) {
        out[0] = 0xFFFFFFFFu;
        out[1] = 0xFFFFFFFFu;
        out[2] = 0xFFFFFFFFu;
        return false;
    }

    out[0] = static_cast<uint32_t>(-cost);

    const int32_t row = static_cast<int32_t>(start) >> 16;
    const int32_t col = static_cast<int32_t>(start & 0xFFFFu);
    uint32_t countOut[6] = {};
    uint32_t linkedOut[4] = {};
    game::astar::RangeTally::Count(countOut, col, row, 0x20, static_cast<int32_t>(player));
    game::astar::RangeTally::CountLinked(linkedOut, col, row, 0x20, static_cast<int32_t>(player));
    out[1] = static_cast<uint32_t>(-static_cast<int32_t>(linkedOut[3] + countOut[5]));

    const uint32_t block = (static_cast<uint32_t>(row >> 4) << 6) + static_cast<uint32_t>(col >> 4);
    const game::map::MapSector &sector = game::map::MapSector::Record(block);
    /* the weights of this sum (0x65F7D0 in the exe), {a, b, c, threshold} per term; nothing writes them */
    static game::astar::WeightPolynomials weights = {{{0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0},
                                                     {1, 0, 0, 0}, {0, 2, 0, 0}, {0, 0, 3, 0}, {0, 0, 0, 4}}};
    out[2] = S4R_WeightPolynomials_Sum(&weights, reinterpret_cast<const uint8_t *>(&sector));
    return true;
}

} /* namespace game::ai::sectors */

bool CC_THISCALL S4R_CAINormalSectorAI_CellTally(game::ai::sectors::CAINormalSectorAI *self, uint32_t id, uint32_t *out)
{
    const bool result = self->CellTally(id, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

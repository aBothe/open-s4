/**
 * @file CAISectorAI_FindAssignPosition.cpp
 * @brief CAISectorAI::FindAssignPosition (0x511B50): finds the building position for a Dark Tribe assignment.
 * @details
 *   Thiscall on the sector AI, four stack arguments (x, y, preferredMinDistance, maxBaseDistance; x and y are pointers), ret 0x10, returns bool.
 *   The start is (*x, *y); its record low word (0x5080F0) must be positive, else false. The player's first building of kind
 *   0x31 (CBuildingLists::FirstFor) starts a walk along BuildingWord2A (0x5089A0). A building whose record low word equals the
 *   start's is scored: the distance d1 to the start (0x5080A0), the influence words of its 16 by 16 block (0x820324; A is the
 *   word of the player's team, diff is the word of the block minus A), the distance d2 from the sector's base (posX, posY) and
 *   a random draw (AI generator, (seed >> 16) & 0x1F):
 *     score = draw - d2 / 8 + diff * 4 - A / 2 - d1;
 *     if d1 < preferredMinDistance: score += (d1 - preferredMinDistance) * 8;
 *     if diff > 0 and A <= 16: score += 50, and if d2 < 50: score += 50 - d2;
 *     if d2 > maxBaseDistance: score += (maxBaseDistance - d2) * 32.
 *   The highest score wins (the first on a tie; the start is -0x100000). The winner's packed position (0x508AB0) is written to
 *   *x (low word) and *y (high word, signed); the result is true. With no candidate the result is false.
 *   Original bug: d2 is Distance(x - baseX, x - baseY): the second term uses the object's x with the base y (not its y).
 *   Callers: the Dark Tribe shamans and the squad manager (both through the owner, the sector AI).
 */

#include "msvc6.h"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/CPlayerManager.hpp"
#include "game/movement/WalkTables.hpp"

namespace {

/* the word of the influence table at 0x820324 (nine words per block of 16 by 16 cells) */
uint16_t InfluenceWord(int32_t index)
{
    return static_cast<uint16_t>(game::movement::WalkTables::CellShorts()[index]);
}

} /* namespace */

namespace game::ai::sectors {

/* 0x511B50 (thiscall, four stack arguments: x, y, preferredMinDistance, maxBaseDistance; ret 0x10; returns bool). See the file comment. */
bool CAISectorAI::FindAssignPosition(uint32_t *x, uint32_t *y, uint32_t preferredMinDistance, uint32_t maxBaseDistance)
{
    const int32_t stride = static_cast<int32_t>(game::map::CellStride());
    const int32_t startX = static_cast<int32_t>(*x);
    const int32_t startY = static_cast<int32_t>(*y);
    const uint32_t startCell = static_cast<uint32_t>(startY) * static_cast<uint32_t>(stride) + static_cast<uint32_t>(startX);
    const int32_t startRecord = static_cast<int32_t>(S4R_AIMapCell_RecordLow(startCell));
    if (startRecord <= 0)
        return false;

    const uint32_t player = PlayerIndex();
    const int32_t team = game::CPlayerManager::Team(static_cast<int>(player));
    const uint32_t first = game::buildings::CBuildingLists::FirstFor(player, 0x31);
    if (first == 0)
        return false;

    const int32_t minStartDistance = static_cast<int32_t>(preferredMinDistance);
    const int32_t maxBaseDistanceValue = static_cast<int32_t>(maxBaseDistance);
    const int32_t baseX = static_cast<int32_t>(posX);
    const int32_t baseY = static_cast<int32_t>(posY);
    uint32_t best = 0;
    int32_t bestScore = -0x100000;
    for (uint32_t cur = first; cur != 0; cur = S4R_AIObjectTable_BuildingWord2A(cur)) {
        const uint32_t packed = S4R_AIObjectTable_Dword4C_508AB0(cur);
        const int32_t xo = static_cast<int32_t>(packed & 0xFFFFu);
        const int32_t yo = static_cast<int32_t>(packed) >> 16;
        const uint32_t cell = static_cast<uint32_t>(yo) * static_cast<uint32_t>(stride) + static_cast<uint32_t>(xo);
        if (S4R_AIMapCell_RecordLow(cell) != static_cast<uint32_t>(startRecord))
            continue;

        const int32_t startDistance = S4R_AIMapCell_Distance_5080A0(xo - startX, yo - startY);
        const int32_t block = (yo >> 4) * 64 + (xo >> 4);
        const int32_t teamInfluence = InfluenceWord(team + 9 * block);
        const int32_t diff = static_cast<int32_t>(InfluenceWord(9 * block)) - teamInfluence;
        /* original: the second term subtracts the base y from x (see the file comment) */
        const int32_t baseDistance = S4R_AIMapCell_Distance_5080A0(xo - baseX, xo - baseY);

        const uint32_t seed = AIRandom().Step();
        const int32_t draw = static_cast<int32_t>((seed >> 16) & 0x1Fu);

        int32_t score = draw - baseDistance / 8 + diff * 4 - teamInfluence / 2 - startDistance;
        if (startDistance < minStartDistance)
            score += (startDistance - minStartDistance) * 8;
        if (diff > 0 && teamInfluence <= 16) {
            score += 50;
            if (baseDistance < 50)
                score += 50 - baseDistance;
        }
        if (baseDistance > maxBaseDistanceValue)
            score += (maxBaseDistanceValue - baseDistance) * 32;

        if (score > bestScore) {
            bestScore = score;
            best = cur;
        }
    }
    if (best == 0)
        return false;

    const uint32_t bestPacked = S4R_AIObjectTable_Dword4C_508AB0(best);
    *x = bestPacked & 0xFFFFu;
    *y = static_cast<uint32_t>(static_cast<int32_t>(bestPacked) >> 16);
    return true;
}

} /* namespace game::ai::sectors */

/* 0x511B50: thunk to CAISectorAI::FindAssignPosition (thiscall, four stack arguments, ret 0x10) */
bool CC_THISCALL S4R_CAISectorAI_FindAssignPosition(game::ai::sectors::CAISectorAI *self, uint32_t *x, uint32_t *y, uint32_t preferredMinDistance, uint32_t maxBaseDistance)
{
    const bool result = self->FindAssignPosition(x, y, preferredMinDistance, maxBaseDistance);
    S4R_NO_TAIL_JUMP();
    return result;
}

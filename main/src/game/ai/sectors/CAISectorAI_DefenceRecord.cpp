/**
 * @file CAISectorAI_DefenceRecord.cpp
 * @brief CAISectorAI::FillDefenceRecord (0x510800): the ten-dword defence record of one object.
 * @details
 *   Thiscall on the sector AI, two stack arguments (the object id and the out pointer), ret 8; eax is the info of the object's
 *   record (the value SetInfo returns). In the original's order:
 *   - the object's packed position (the dword at +0x4C: x in the low word, y in the high word, signed) and the sector's player
 *     index (the player's +0xC);
 *   - TallyBlocks (0x5090F0, in this file) with (player, x, y, out);
 *   - RangeTally::Count into a six-dword local array with (x, y), radius 0x20 and the player;
 *   - out[8] = local[3] and out[9] = local[5];
 *   - AttachRecord(id, 1): the record's stamp (+4) gets the game tick (0x7D8950), and its SetInfo(0) gives the info. The info
 *     (a CAIEntityInfoTower, the only kind-0 info) gets local[3], local[4] and local[5] in its three dwords (+8, +0xC, +0x10).
 *   The ten-dword out record is not zeroed (as the original); the words 0..7 are written by TallyBlocks only.
 *   The original's exception frame is not reproduced: the body has no destructor call (C++ EH is off in this build).
 */

#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/ai/CAIMain.hpp"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/ai/entities/CAIEntityInfoTower.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/astar/RangeTally.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::ai::sectors {

namespace {
/* the (dx, dy) dword pairs of the inner ring (8 blocks) and of the outer ring (16 blocks) */
const uint32_t kInnerRing = EXE_ADDRESS(0x005F62D8);
const uint32_t kOuterRing = EXE_ADDRESS(0x005F6318);

/* the block offset i of a ring: its dx and dy dwords, eight bytes per pair */
int32_t RingDeltaX(uint32_t ring, uint32_t i) { return GAME_VAR(int32_t, ring + 8 * i); }
int32_t RingDeltaY(uint32_t ring, uint32_t i) { return GAME_VAR(int32_t, ring + 8 * i + 4); }

/* counts the blocks of one ring (dx, dy pairs) around (bx, by) whose byte has the player's bit or a bit of the mask */
void TallyRing(uint32_t ring, uint32_t pairs, uint32_t bx, uint32_t by, uint32_t bit, uint32_t mask, uint32_t &own, uint32_t &enemy)
{
    for (uint32_t i = 0; i < pairs; ++i) {
        const uint32_t x = static_cast<uint32_t>(RingDeltaX(ring, i)) + bx;
        const uint32_t y = static_cast<uint32_t>(RingDeltaY(ring, i)) + by;
        if (x < 0x40 && y < 0x40) {
            const uint32_t b = CAISectorAI::BlockMaskAt((y << 6) + x);
            own += (b & bit) != 0;
            enemy += (b & mask) != 0;
        }
    }
}
}

/* 0x5090F0 (cdecl, plain ret). */
uint32_t CAISectorAI::TallyBlocks(uint32_t player, int32_t x, int32_t y, uint32_t *out)
{
    const int32_t by = y >> 4;
    const int32_t bx = x >> 4;
    const uint32_t mask = game::ai::AIMaskTables::SearchMasks()[player];
    const uint32_t bit = static_cast<uint32_t>(static_cast<int32_t>(1u << (player & 31)) >> 1);
    const uint32_t b = BlockMaskAt((by << 6) + bx);

    const uint32_t own0 = (b & bit) != 0;
    out[0] = own0;
    const uint32_t enemy0 = (b & mask) != 0;
    out[4] = enemy0;

    uint32_t own1 = 0;
    uint32_t enemy1 = 0;
    TallyRing(kInnerRing, 8, bx, by, bit, mask, own1, enemy1);
    out[1] = own1;
    out[5] = enemy1;

    uint32_t own2 = 0;
    uint32_t enemy2 = 0;
    TallyRing(kOuterRing, 16, bx, by, bit, mask, own2, enemy2);
    out[2] = own2;
    out[6] = enemy2;

    out[3] = own2 + 4 * ((own0 << 4) + own1);
    const uint32_t enemyKey = (enemy0 << 4) + enemy1;
    out[7] = enemy2 + 4 * enemyKey;
    return enemyKey;
}

/* 0x510800 (thiscall, two stack arguments: the id and the out pointer; ret 8; returns the info). See the file comment. */
entities::CAIEntityInfoEx *CAISectorAI::FillDefenceRecord(uint32_t id, uint32_t *out)
{
    /* the packed position (+0x4C of the object, read without a kind check, as the original) */
    const uint32_t packed = static_cast<uint32_t>(
        static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id])->point4C);
    const uint32_t x = packed & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint32_t player = PlayerIndex();

    TallyBlocks(player, static_cast<int32_t>(x), y, out);

    uint32_t tally[6];
    game::astar::RangeTally::Count(tally, static_cast<int32_t>(x), y, 0x20, static_cast<int32_t>(player));

    out[8] = tally[3];
    out[9] = tally[5];

    taskforce::CAITaskForceMember *const record = game::ai::AttachRecord(id, 1u);
    record->stamp = game::ai::CAIMain::GameTick();
    entities::CAIEntityInfoEx *const info = record->SetInfo(0u);

    /* the info is the tower info of kind 0 (CAIEntityInfoTower::Create): its three dwords take the tally values */
    entities::CAIEntityInfoTower *const tower = static_cast<entities::CAIEntityInfoTower *>(info);
    tower->field08 = tally[3];
    tower->field0C = tally[4];
    tower->field10 = tally[5];
    return info;
}

} /* namespace game::ai::sectors */

/* 0x5090F0: thunk to CAISectorAI::TallyBlocks (cdecl, four stack arguments, plain ret) */
uint32_t CC_CDECL S4R_CAISectorAI_TallyBlocks(uint32_t player, int32_t x, int32_t y, uint32_t *out)
{
    const uint32_t result = game::ai::sectors::CAISectorAI::TallyBlocks(player, x, y, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x510800: thunk to CAISectorAI::FillDefenceRecord (thiscall, two stack arguments, ret 8; returns the info) */
game::ai::entities::CAIEntityInfoEx *CC_THISCALL S4R_CAISectorAI_FillDefenceRecord(game::ai::sectors::CAISectorAI *self, uint32_t id, uint32_t *out)
{
    game::ai::entities::CAIEntityInfoEx *const result = self->FillDefenceRecord(id, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

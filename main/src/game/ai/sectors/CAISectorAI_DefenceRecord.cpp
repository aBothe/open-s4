/**
 * @file CAISectorAI_DefenceRecord.cpp
 * @brief CAISectorAI::FillDefenceRecord (0x510800): the ten-dword defence record of one object.
 * @details
 *   Thiscall on the sector AI, two stack arguments (the object id and the out pointer), ret 8; eax is the info of the object's
 *   record (the value SetInfo returns). In the original's order:
 *   - the object's packed position (the dword at +0x4C: x in the low word, y in the high word, signed) and the sector's player
 *     index (the player's +0xC);
 *   - 0x5090F0 (cdecl, not rebuilt) with (player, x, y, out);
 *   - RangeTally::Count into a six-dword local array with (x, y), radius 0x20 and the player;
 *   - out[8] = local[3] and out[9] = local[5];
 *   - AttachRecord(id, 1): the record's stamp (+4) gets the game tick (0x7D8950), and its SetInfo(0) gives the info. The info
 *     (a CAIEntityInfoTower, the only kind-0 info) gets local[3], local[4] and local[5] in its three dwords (+8, +0xC, +0x10).
 *   The ten-dword out record is not zeroed (as the original); the words 0..7 are written by 0x5090F0 only.
 *   The original's exception frame is not reproduced: the body has no destructor call (C++ EH is off in this build).
 */

#include "s4.h"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/ai/entities/CAIEntityInfoTower.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/astar/RangeTally.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::ai::sectors {

/* 0x510800 (thiscall, two stack arguments: the id and the out pointer; ret 8; returns the info). See the file comment. */
entities::CAIEntityInfoEx *CAISectorAI::FillDefenceRecord(uint32_t id, uint32_t *out)
{
    /* the packed position (+0x4C of the object, read without a kind check, as the original) */
    const uint32_t packed = static_cast<uint32_t>(
        static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id])->point4C);
    const uint32_t x = packed & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint32_t player = PlayerIndex();

    /* 0x5090F0: cdecl, four arguments (player, x, y, out); its writes to out are not analysed yet */
    ((void(CC_CDECL *)(uint32_t, uint32_t, int32_t, uint32_t *))0x005090F0u)(player, x, y, out);

    uint32_t tally[6];
    game::astar::RangeTally::Count(tally, static_cast<int32_t>(x), y, 0x20, static_cast<int32_t>(player));

    out[8] = tally[3];
    out[9] = tally[5];

    taskforce::CAITaskForceMember *const record = game::ai::AttachRecord(id, 1u);
    record->stamp = AI_GAME_TICK;
    entities::CAIEntityInfoEx *const info = record->SetInfo(0u);

    /* the info is the tower info of kind 0 (CAIEntityInfoTower::Create): its three dwords take the tally values */
    entities::CAIEntityInfoTower *const tower = static_cast<entities::CAIEntityInfoTower *>(info);
    tower->field08 = tally[3];
    tower->field0C = tally[4];
    tower->field10 = tally[5];
    return info;
}

} /* namespace game::ai::sectors */

/* 0x510800: thunk to CAISectorAI::FillDefenceRecord (thiscall, two stack arguments, ret 8; returns the info) */
game::ai::entities::CAIEntityInfoEx *CC_THISCALL S4R_CAISectorAI_FillDefenceRecord(game::ai::sectors::CAISectorAI *self, uint32_t id, uint32_t *out)
{
    game::ai::entities::CAIEntityInfoEx *const result = self->FillDefenceRecord(id, out);
    S4R_NO_TAIL_JUMP();
    return result;
}

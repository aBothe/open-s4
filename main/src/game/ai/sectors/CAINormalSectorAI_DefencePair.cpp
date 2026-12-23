/**
 * @file CAINormalSectorAI_DefencePair.cpp
 * @brief CAINormalSectorAI::DefencePair (0x5122E0): pairs a defence object with a partner of the towers list.
 * @details
 *   Thiscall on the sector AI, one stack argument (the object id), ret 4. Its only caller is DefenceEvaluation (0x5123B0),
 *   which ignores eax, so the port returns void: the original's eax differs at each exit (the record, the TakeNode result,
 *   the partner record, or the PostPlaceEvent return), and nothing reads it.
 *   The steps, in the original's order:
 *   - the object's record (AttachRecord with flag 1); when the object's role has byte +0x1D set, the record's pairedId
 *     (+2) is cleared and the function ends;
 *   - the record's pairedId: when it is not 0 and the record of that id (flag 0) exists and its pairedId is this id, the
 *     function ends;
 *   - the object's packed position (+0x4C); 0x510970 (thiscall, (packed, 2, 1), not rebuilt);
 *   - TakeNode on the towers list (the node is towers, value packed, kind 2, limit 9999); the function ends when the result is
 *     not above zero (signed);
 *   - the record's pairedId becomes the taken id; the taken id's record (AttachRecord with flag 1) gets this id as pairedId;
 *   - 0x510A50 (thiscall, the packed position, ret 4, not rebuilt) gives a position; PostPlaceEvent(taken, low word, high word
 *     (signed), 1).
 *   The original's exception frame is not reproduced: the body has no destructor call (C++ EH is off in this build).
 */

#include "s4.h"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::ai::sectors {

/* 0x5122E0 (thiscall, one stack argument: the id; ret 4). See the file comment. */
void CAINormalSectorAI::DefencePair(uint32_t id)
{
    game::simulation::CBuilding *const building =
        static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]);
    taskforce::CAITaskForceMember *const record = game::ai::AttachRecord(id, 1u);

    /* the object's role has its byte +0x1D set: the record's pair is cleared, and nothing else is done */
    if (building->role->byte1D != 0) {
        record->pairedId = 0;
        return;
    }

    /* the record's pair (+2): when that object's record has this id as its pair, the two are already paired */
    const uint32_t partnerId = record->pairedId;
    if (partnerId != 0) {
        taskforce::CAITaskForceMember *const partner = game::ai::AttachRecord(partnerId, 0u);
        if (partner != nullptr && static_cast<uint32_t>(partner->pairedId) == id)
            return;
    }

    const uint32_t packed = static_cast<uint32_t>(building->point4C);

    /* 0x510970: thiscall on this, three stack arguments (packed, 2, 1); ret 0xC; not rebuilt. Its result is not used. */
    ((void(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x00510970u)(this, packed, 2u, 1u);

    /* the nearest member of the towers list (kind 2, limit 9999) */
    const int32_t taken = static_cast<int32_t>(TakeNode(&towers, packed, 2u, 9999));
    if (taken <= 0)
        return;

    record->pairedId = static_cast<uint16_t>(taken);
    taskforce::CAITaskForceMember *const takenRecord = game::ai::AttachRecord(static_cast<uint32_t>(taken), 1u);
    takenRecord->pairedId = static_cast<uint16_t>(id);

    /* 0x510A50: thiscall on this, one stack argument (packed), ret 4, returns a packed position; not rebuilt */
    const uint32_t pos = ((uint32_t(CC_THISCALL *)(void *, uint32_t))0x00510A50u)(this, packed);
    const uint32_t x = pos & 0xFFFFu;
    const uint32_t y = static_cast<uint32_t>(static_cast<int32_t>(pos) >> 16);
    game::ai::PostPlaceEvent(static_cast<uint32_t>(taken), x, y, 1u);
}

} /* namespace game::ai::sectors */

/* 0x5122E0: thunk to CAINormalSectorAI::DefencePair (thiscall, one stack argument, ret 4; no result) */
void CC_THISCALL S4R_CAINormalSectorAI_DefencePair(game::ai::sectors::CAINormalSectorAI *self, uint32_t id)
{
    self->DefencePair(id);
    S4R_NO_TAIL_JUMP();
}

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
 *   - the object's packed position (+0x4C); TakeNearestForList (0x510970) with (packed, 2, 1);
 *   - TakeNode on the towers list (the node is towers, value packed, kind 2, limit 9999); the function ends when the result is
 *     not above zero (signed);
 *   - the record's pairedId becomes the taken id; the taken id's record (AttachRecord with flag 1) gets this id as pairedId;
 *   - DefencePosition (0x510A50) gives a position; PostPlaceEvent(taken, low word, high word (signed), 1).
 *   The two helpers 0x510970 and 0x510A50 are in this file too.
 *   The original's exception frame is not reproduced: the body has no destructor call (C++ EH is off in this build).
 */

#include "s4.h"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/sectors/AssignPicker.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/map/Landscape.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/simulation/CObjectList.hpp"

namespace game::ai::sectors {

namespace {
/* the six direction pairs (dx, dy) of 0x5F7F68 */
constexpr uint32_t kSixDirections = 0x005F7F68;
/* the ring tables: the offset count of ring r is the word at 0x66E5BE + 4 * r, the offsets are signed byte pairs from 0x66E6EC */
constexpr uint32_t kRingCountTable = 0x0066E5BE;
constexpr uint32_t kRingOffsetTable = 0x0066E6EC;
}

/* 0x510970 (thiscall, three stack arguments; ret 0xC). No result is read. 0x50B890 (AssignPicker: add the members of the given
   kinds) stays original. */
void CAINormalSectorAI::TakeNearestForList(uint32_t packedPos, uint32_t listIndex, uint8_t onlyIfEmpty)
{
    taskforce::CAITaskForce *const list = items[listIndex];
    if (list == nullptr)
        return;
    if (onlyIfEmpty != 0 && list->childCount > 0)
        return;

    const uint32_t kindMask = 1u << (listIndex & 31);
    AssignPicker picker;
    picker.Init(packedPos);
    /* the count array is zeroed after the constructor (rep stosd of 0x50 dwords) */
    for (uint32_t i = 0; i < 0x50; ++i)
        picker.count[i] = 0;

    taskforce::CAITaskForce *node = group.lists[2];
    while (node != nullptr) {
        const int32_t subtype = node->subtype;
        taskforce::CAITaskForce *const next = node->listNext;
        if (subtype == 5)
            ((void(CC_THISCALL *)(AssignPicker *, taskforce::CAITaskForce *, uint32_t))0x0050B890u)(&picker, node, kindMask);
        node = next;
    }

    picker.row = 0;
    picker.counter = -1;
    picker.Pick();
    const int32_t id = picker.Entry();
    if (id > 0)
        list->AddCandidate(static_cast<uint32_t>(id), 0);
}

/* 0x510A50 (thiscall, one stack argument; ret 4). */
uint32_t CAINormalSectorAI::DefencePosition(uint32_t packedPos) const
{
    const uint32_t owner = PlayerIndex();
    const uint32_t sector = sectorNumber;
    const uint32_t px = packedPos & 0xFFFFu;
    const uint32_t py = static_cast<uint32_t>(static_cast<int32_t>(packedPos) >> 16);
    int32_t counts[6] = {0, 0, 0, 0, 0, 0};

    for (uint32_t i = 0; i < 6; ++i) {
        const uint32_t dx = static_cast<uint32_t>(GAME_VAR(int32_t, kSixDirections + 8 * i));
        const uint32_t dy = static_cast<uint32_t>(GAME_VAR(int32_t, kSixDirections + 8 * i + 4));
        uint32_t x = px;
        uint32_t y = py;
        int32_t n = 0;
        for (int32_t step = 0; step < 8; ++step) {
            y += dy;
            x += dx;
            const uint32_t width = GAME_VAR(uint32_t, 0x007D8948);
            if (!(x < width && y < width))
                break;
            if (game::ai::MapCellRecordNibble(static_cast<game::map::CellIndex>(width * y + x)) != owner)
                break;
            const uint32_t record = game::ai::MapCellRecordLow(
                static_cast<game::map::CellIndex>(GAME_VAR(uint32_t, 0x007D8948) * y + x));
            if (record != 0 && record != sector)
                break;
            n += (record != 0 ? 1 : 0) + 1;
        }
        counts[i] = n;
    }

    int32_t best = -1;
    int32_t bestScore = 0;
    for (int32_t i = 0; i < 6; ++i) {
        if (counts[i] > 0) {
            const int32_t score = counts[(i + 5) % 6] + counts[(i + 1) % 6] + counts[i] * 4;
            if (score > bestScore) {
                bestScore = score;
                best = i;
            }
        }
    }
    if (best < 0)
        return packedPos;

    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t startX6 = px + 6 * static_cast<uint32_t>(GAME_VAR(int32_t, kSixDirections + 8 * best));
    const uint32_t startY6 = py + 6 * static_cast<uint32_t>(GAME_VAR(int32_t, kSixDirections + 8 * best + 4));
    const int32_t count = static_cast<int32_t>(GAME_VAR(uint16_t, kRingCountTable + 4 * 8));
    int32_t k = 0;
    while (k <= count) {
        const uint32_t x = startX6 + static_cast<uint32_t>(static_cast<int32_t>(GAME_VAR(int8_t, kRingOffsetTable + 4 * k)));
        const uint32_t y = startY6 + static_cast<uint32_t>(static_cast<int32_t>(GAME_VAR(int8_t, kRingOffsetTable + 4 * k + 1)));
        ++k;
        if (x < width && y < width) {
            const uint32_t tile = game::map::Landscape::Get().TileIds()[width * y + x];
            if (game::map::TileRecord::At(tile).Sector() == sector)
                return (y << 16) + x;
        }
    }
    return packedPos;
}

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

    TakeNearestForList(packed, 2u, 1);

    /* the nearest member of the towers list (kind 2, limit 9999) */
    const int32_t taken = static_cast<int32_t>(TakeNode(&towers, packed, 2u, 9999));
    if (taken <= 0)
        return;

    record->pairedId = static_cast<uint16_t>(taken);
    taskforce::CAITaskForceMember *const takenRecord = game::ai::AttachRecord(static_cast<uint32_t>(taken), 1u);
    takenRecord->pairedId = static_cast<uint16_t>(id);

    const uint32_t pos = DefencePosition(packed);
    const uint32_t x = pos & 0xFFFFu;
    const uint32_t y = static_cast<uint32_t>(static_cast<int32_t>(pos) >> 16);
    game::ai::PostPlaceEvent(static_cast<uint32_t>(taken), x, y, 1u);
}

} /* namespace game::ai::sectors */

/* 0x510970: thunk to CAINormalSectorAI::TakeNearestForList (thiscall, three stack arguments, ret 0xC) */
void CC_THISCALL S4R_CAINormalSectorAI_TakeNearestForList(game::ai::sectors::CAINormalSectorAI *self, uint32_t packedPos, uint32_t listIndex, uint32_t onlyIfEmpty)
{
    self->TakeNearestForList(packedPos, listIndex, static_cast<uint8_t>(onlyIfEmpty));
    S4R_NO_TAIL_JUMP();
}

/* 0x510A50: thunk to CAINormalSectorAI::DefencePosition (thiscall, one stack argument, ret 4) */
uint32_t CC_THISCALL S4R_CAINormalSectorAI_DefencePosition(const game::ai::sectors::CAINormalSectorAI *self, uint32_t packedPos)
{
    const uint32_t result = self->DefencePosition(packedPos);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5122E0: thunk to CAINormalSectorAI::DefencePair (thiscall, one stack argument, ret 4; no result) */
void CC_THISCALL S4R_CAINormalSectorAI_DefencePair(game::ai::sectors::CAINormalSectorAI *self, uint32_t id)
{
    self->DefencePair(id);
    S4R_NO_TAIL_JUMP();
}

/**
 * @file CAINormalSectorAI_DefenceEvaluation.cpp
 * @brief CAINormalSectorAI::DefenceEvaluation (0x5123B0, thiscall, no arguments, ret 0; returns bool in al; namespace game::ai::sectors).
 * @details
 *   The defence evaluation of the sector AI, run by the defence agent's tick (CAIAgentEvalDefence, 0x505710). It does nothing when the
 *   sector number (kSectorNumber) is zero. The current object of the kind cursor (kKindCursor, found at +0x18) is kept when it is a
 *   building of the sector's player (ObjectKindNibbleFlagged with kind 0xC, and ObjectByte20HighNibble equal to the player at the
 *   sector reference's +0xC); otherwise the cursor restarts (Begin). The result is true when the cursor had no current object on entry.
 *   The loop runs while the counter is below 50 (signed) and an object is left. The object's cell goes through the record low word
 *   (0x5080F0); when that equals the sector number, 0x510800 fills a ten-dword record for the object, the object is inserted into the
 *   keyed lists at kPart108 and kPart294, 0x5122E0 runs for the object, and the cursor moves on (Next). The counter goes up by one per
 *   iteration and by ten more on a match.
 *   After the loop, when a matched object had a count above zero (the flag at [esp+0x16] after a push, the same slot as [esp+0x12]
 *   at the tail), and the game tick plus 15 is below the key of the agent at +0xCD8 (+0xCDC, unsigned) and that agent has a
 *   scheduler (+0xCEC), the scheduler's SetKey (0x503370) moves the agent to the tick plus 15.
 *   Bug of the original kept: a cell that is not in the sector leaves the object as the current one, and Next is not called on that
 *   path, so the loop tests the same object again (the counter still rises) until the counter reaches 50.
 *   The ten-dword record of 0x510800 is not zeroed by the original; the port leaves it uninitialised as well.
 */
#include "s4.h"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/sectors/CAIKeyedRecordList.hpp"
#include "game/ai/CBuildingKindCursor.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/agents/CAIScheduler.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/ObjectBase.hpp"

namespace game::ai::sectors {

/* 0x5123B0 (thiscall, no arguments; ret 0; al = the result): DefenceEvaluation. See the file comment. */
bool CAINormalSectorAI::DefenceEvaluation()
{
    char *base = reinterpret_cast<char *>(this);

    /* the sector number at +0x104: zero means no evaluation */
    const uint32_t sectorNumber = *reinterpret_cast<const uint32_t *>(base + kSectorNumber);
    if (sectorNumber == 0) {
        return false;
    }

    CBuildingKindCursor *cursor = reinterpret_cast<CBuildingKindCursor *>(base + kKindCursor);

    /* the result: true when the cursor has no current object on entry */
    bool result = false;
    uint32_t id = cursor->found;
    bool keep = false;
    if (id == 0) {
        result = true;
    } else if (game::ai::ObjectKindNibbleFlagged(id, 0xCu)) {
        /* a building of the sector's player keeps the current object */
        const char *sectorRef = *reinterpret_cast<const char *const *>(base + kSectorRef);
        const uint32_t player = *reinterpret_cast<const uint32_t *>(sectorRef + 0x0C);
        keep = (game::ai::ObjectByte20HighNibble(id) == player);
    }
    if (!keep) {
        id = cursor->Begin();
    }

    int32_t counter = 0;
    /* set when a matched object has a count above zero */
    uint8_t loopFlag = 0;

    if (id != 0) {
        for (;;) {
            game::simulation::ObjectBase *obj = reinterpret_cast<game::simulation::ObjectBase *const *>(static_cast<uintptr_t>(0x00738A4Cu))[id];
            ++counter;
            const uint32_t cell = static_cast<uint32_t>(
                static_cast<game::simulation::CBuilding *>(obj)->CellOfPoint4C());
            const uint32_t recordLow = S4R_AIMapCell_RecordLow(cell);

            if (recordLow == sectorNumber) {
                counter += 10;
                uint32_t out[10];  /* the record of 0x510800; not zeroed, as in the original */
                ((void (CC_THISCALL *)(void *, uint32_t, uint32_t *))0x00510800)(this, id, out);

                /* out[9] is the count: the third value is its signed minimum with 0xFFF */
                const int32_t count = static_cast<int32_t>(out[9]);
                const uint32_t capped = (count < 0xFFF) ? static_cast<uint32_t>(count) : 0xFFFu;
                const uint32_t value1 = ((out[9] * 4u - out[8]) << 12) + capped;
                reinterpret_cast<CAIKeyedRecordList *>(base + kPart108)->Insert(id, value1);
                const uint32_t value2 = out[7] * 4u - out[3];
                reinterpret_cast<CAIKeyedRecordList *>(base + kPart294)->Insert(id, value2);

                loopFlag = static_cast<uint8_t>(loopFlag | (count > 0 ? 1u : 0u));
                ((void (CC_THISCALL *)(void *, uint32_t))0x005122E0)(this, id);
                id = cursor->Next();
            }

            /* the loop continues while the counter is below 50 (signed) and an object is left */
            if (!(counter < 50 && id != 0)) {
                break;
            }
        }
    }

    if (loopFlag != 0) {
        const uint32_t due = AI_GAME_TICK + 0xFu;
        agents::CAIScheduler *const scheduler = *reinterpret_cast<agents::CAIScheduler **>(base + 0xCEC);
        if (due < *reinterpret_cast<const uint32_t *>(base + 0xCDC) && scheduler != nullptr) {
            scheduler->SetKey(reinterpret_cast<agents::CAIAgent *>(base + 0xCD8), due);
        }
    }

    return result;
}

} /* namespace game::ai::sectors */

bool CC_THISCALL S4R_CAINormalSectorAI_DefenceEvaluation(game::ai::sectors::CAINormalSectorAI *self)
{
    const bool result = self->DefenceEvaluation();
    S4R_NO_TAIL_JUMP();
    return result;
}

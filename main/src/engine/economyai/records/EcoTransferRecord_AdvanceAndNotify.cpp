/*
 * EcoTransferRecord_AdvanceAndNotify.cpp - 0x19808DE0 of EconomyAI.dll, slot 3 of EcoTransferRecord. The owner's word at +0x20
 * (scanStartRecordId of the storage) is set to the record's id when 0 and cleared again by the tail when it still holds the id.
 * The pending pairs go to slot 2 of the eco manager, then slot 3 gives the next phase.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoTransferRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the phase that makes the slot notify the owner (the listing compares phase with 2) */
constexpr int32_t kPhaseNotifying = 2;
/* the state the tail (phase not notifying, or phase 2 after the call is not 2) leaves */
constexpr int32_t kStateAfterTail = 1;

} /* namespace */

/* 0x19808DE0 (thiscall, no arguments; ret 0; returns 1 in eax):
 *   if owner.word20 == 0: owner.word20 = id
 *   if phase == 2:
 *     if unknown34 == 0 and completedByte == 0: for each pending pair (the count is (B - A) / 4, re-read at each step):
 *       manager.slot2(value, low word, high word)
 *     phase = manager.slot3(value); unknown34 += 1
 *     if phase == 2: return 1
 *   if owner.word20 == id: owner.word20 = 0
 *   state = 1; return 1 */
bool EcoTransferRecord::Execute()
{
    if (owner->scanStartRecordId == 0)
        owner->scanStartRecordId = static_cast<uint32_t>(id);

    if (phase == kPhaseNotifying) {
        if (unknown34 == 0 && completedByte == 0) {
            for (int32_t pairIndex = 0; pendingPoints.first != nullptr; ++pairIndex) {
                /* sar on the signed difference, then an unsigned compare (jae) with the index */
                const int32_t pendingDifference = static_cast<int32_t>(
                    static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pendingPoints.last)) -
                    static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pendingPoints.first)));
                const uint32_t pendingCount = static_cast<uint32_t>(pendingDifference >> 2);
                if (static_cast<uint32_t>(pairIndex) >= pendingCount)
                    break;
                const uint32_t pendingWord = pendingPoints.first[pairIndex];
                owner->parent->evaluatorObject->Slot2(static_cast<uint32_t>(value), pendingWord & 0xFFFFu,
                                                      static_cast<uint32_t>(static_cast<int32_t>(pendingWord) >> 16));
            }
        }
        phase = static_cast<int32_t>(owner->parent->evaluatorObject->Slot3(static_cast<uint32_t>(value)));
        ++unknown34;
        if (phase == kPhaseNotifying)
            return true;
    }

    if (owner->scanStartRecordId == static_cast<uint32_t>(id))
        owner->scanStartRecordId = 0;
    subKind = kStateAfterTail;
    return true;
}

} /* namespace engine::economyai */

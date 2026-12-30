/*
 * EcoDemandRecord_Plan.cpp - 0x19807FC0, slot 3 of EcoDemandRecord. Names are guesses.
 * The block at +0x64 is an EcoSectorPlanner, and the six dwords at +0x4C are the
 * codes of what has to be there first (EcoSectorPlanner::FillRequiredCodes fills only the first). The exception frame of the
 * original is not reproduced.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/records/EcoTransferRecord.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/nodes/EcoKeyedListNode.hpp"
#include "engine/economyai/planning/EcoActionQueue.hpp"
#include "engine/economyai/planning/EcoGoalSlots.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* the size the original passes to operator new */
constexpr uint32_t kPlannerBytes = 0x48;
/* the phase of a transfer record that takes target cells */
constexpr int32_t kTransferPhaseNotifying = 2;
/* the state values the slot stores in +0x14 of this record and of the transfer record */
constexpr int32_t kStateStarted = 1;
constexpr int32_t kStateDone = 3;
/* the record kind of the goal record (its functions are those of EcoGoalSlots) */
constexpr int32_t kGoalRecordKind = 3;

} /* namespace */

/* 0x19807FC0 (thiscall, no arguments; ret 0; returns al, 0 on every path) */
bool EcoDemandRecord::Execute()
{
    EcoSectorStorage *const storage = owner;
    EcoNodeRegistry *const registry = reinterpret_cast<EcoNodeRegistry *>(storage);
    EcoTransferRecord *transfer = nullptr; /* the last one found by the loop over the codes */
    bool waiting = false;

    if (flagByte == 0) {
        EcoSectorPlanner *created = nullptr;
        void *const block = EconomyNew(kPlannerBytes);
        if (block != nullptr)
            created = static_cast<EcoSectorPlanner *>(block)->Construct(reinterpret_cast<EcoSectorContext *>(storage->parent),
                                                                        id);
        auxiliaryBlock = created;
        flagByte = 1;
    } else {
        auxiliaryBlock->configuredValue = id;
    }

    EcoSectorPlanner *planner = auxiliaryBlock;
    int32_t *const codes = requiredCodes;
    planner->FillRequiredCodes(this, codes);

    if (codes[0] != 0) {
        for (int32_t index = 0; codes[index] != 0; ++index) {
            const int32_t code = codes[index];
            transfer = reinterpret_cast<EcoTransferRecord *>(registry->FindKindCNodeByField2C(code));
            if (transfer == nullptr) {
                void *const block = operator new(sizeof(EcoTransferRecord));
                EcoTransferRecord *const created =
                    block != nullptr ? ::new (block) EcoTransferRecord(static_cast<uint32_t>(codes[index])) : nullptr;
                storage->AddRecord(created);
                if (index == 0)
                    waiting = true;
            } else if (transfer->phase == kTransferPhaseNotifying) {
                if (auxiliaryFlag == 0) {
                    /* the first code and the fifth argument, whichever code is being handled */
                    transfer->QueueCellsAroundTargets(codes[0], fifthValueCopy);
                    auxiliaryFlag = 1;
                }
                if (index == 0)
                    waiting = true;
            }
        }
        if (waiting) {
            continueScanFlag = 1;
            return false;
        }
    }

    if (!registry->NoUnclaimedKindBNodeWith(id)) {
        continueScanFlag = 1;
        return false;
    }

    planner = auxiliaryBlock;
    planner->status = 0;
    EcoActionQueue *const queue = reinterpret_cast<EcoActionQueue *>(planner);
    const int32_t node = queue->InsertNode(secondValue, thirdValue, fourthValue, fifthValue, sixthValue);
    pendingObject = reinterpret_cast<EcoKeyedListNode *>(static_cast<uintptr_t>(node));

    if (node != 0) {
        reinterpret_cast<EcoActionQueue *>(auxiliaryBlock)
            ->ApplySlot7ToKeyedTreeIfPresent(pendingObject);
        reinterpret_cast<EcoSectorStorage *>(static_cast<uintptr_t>(storage->keyAtZero))
            ->ResetWhenSecondArgumentIs(static_cast<uint32_t>(id));
        subKind = kStateStarted;
        registry->SetNodeStateFromFlag(storedValue, 1);
        subKind = kStateDone;
        if (transfer != nullptr)
            transfer->subKind = kStateDone;
        return false;
    }

    subKind = kStateStarted;
    const int32_t status = auxiliaryBlock->status;
    if (status == 3 || status == 1) {
        mode = 1;
        registry->SetNodeStateFromFlag(storedValue, 0);
        reinterpret_cast<EcoSectorStorage *>(static_cast<uintptr_t>(storage->keyAtZero))
            ->ResetWhenSecondArgumentIs(static_cast<uint32_t>(id));
        subKind = kStateDone;
        if (transfer != nullptr) {
            transfer->subKind = kStateDone;
            /* the goal record is used without a null check, as in the original */
            static_cast<EcoGoalSlots *>(storage->FindRecordByKind(kGoalRecordKind))->RemoveFromTenSlots(transfer->value);
        }
    }
    if (auxiliaryBlock->status == 0) {
        mode = 2;
        reinterpret_cast<EcoSectorStorage *>(static_cast<uintptr_t>(storage->keyAtZero))
            ->ResetWhenSecondArgumentIs(static_cast<uint32_t>(id));
        registry->SetNodeStateFromFlag(storedValue, 0);
    }
    return false;
}

} /* namespace engine::economyai */

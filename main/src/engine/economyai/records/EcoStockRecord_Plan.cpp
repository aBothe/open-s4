/*
 * EcoStockRecord_Plan.cpp - EcoStockRecord::PlanStock (0x19808450, vtable slot 3 of 0x19816238). Names are guesses. The owner
 * (+0x28) is the EcoSectorStorage and the subobject at +0x48 an EcoSectorPlanner; the first of the slots at +0x4C is the code
 * of what has to be there first. The exception frame of the original is not reproduced.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoStockRecord.hpp"
#include "engine/economyai/records/EcoTransferRecord.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/planning/EcoActionQueue.hpp"
#include "engine/economyai/sector/EcoSectorPlanner.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

namespace {

/* the size the original passes to operator new */
constexpr uint32_t kTransferRecordBytes = 0x50;
/* the phases of a transfer record that the slot acts on */
constexpr int32_t kTransferPhaseStarted = 1;
constexpr int32_t kTransferPhaseNotifying = 2;

/* a point in cells to sixteenths of a cell, at the middle of the cell */
constexpr uint32_t kMiddleOfCell = 0x80008u;

} /* namespace */

/* 0x19808450 (thiscall, no arguments; ret 0; returns al: 1 only when a node was inserted) */
bool EcoStockRecord::PlanStock()
{
    EcoSectorStorage *const storage = static_cast<EcoSectorStorage *>(ownerObject);
    EcoNodeRegistry *const registry = reinterpret_cast<EcoNodeRegistry *>(storage);
    EcoSectorPlanner *const planner = static_cast<EcoSectorPlanner *>(subobject);
    planner->configuredValue = identifier;

    if (zeroedSlots[0] != 0) {
        EcoTransferRecord *const transfer =
            reinterpret_cast<EcoTransferRecord *>(registry->FindKindCNodeByField2C(zeroedSlots[0]));
        if (transfer == nullptr) {
            EcoTransferRecord *created = nullptr;
            void *const block = EconomyNew(kTransferRecordBytes);
            if (block != nullptr)
                created = static_cast<EcoTransferRecord *>(block)->Construct(static_cast<uint32_t>(zeroedSlots[0]));
            storage->AddRecord(reinterpret_cast<EcoSectorRecord *>(created));
            return false;
        }
        const int32_t phase = transfer->phase;
        if (phase == kTransferPhaseNotifying && flagByte == 0) {
            const int32_t point = static_cast<EcoSectorPlanner *>(subobject)->TargetPointOfProduct(
                thirdArgument, fourthArgument, fifthArgument, sixthArgument, seventhArgument);
            transfer->QueueCellsAroundTargets(
                zeroedSlots[0], static_cast<int32_t>((static_cast<uint32_t>(point) << 4) + kMiddleOfCell));
            flagByte = 1;
            failureFlag = 1;
            return false;
        }
        if (phase == kTransferPhaseStarted) {
            /* no null check of the record, as in the original */
            storage->FindRecordById(registry->FollowKindBChainId(identifier))->key40 = 1;
            return false;
        }
    }

    if (!registry->NoUnclaimedKindBNodeWith(identifier)) {
        failureFlag = 1;
        return false;
    }

    static_cast<EcoSectorPlanner *>(subobject)->status = 0;
    const int32_t node = reinterpret_cast<EcoActionQueue *>(subobject)->InsertNode(
        thirdArgument, fourthArgument, fifthArgument, sixthArgument, seventhArgument);
    pendingObject = reinterpret_cast<void *>(static_cast<uintptr_t>(node));

    if (node != 0) {
        unknownCounter = 2;
        state = 1;
        registry->MarkKindBNodesWithLinkedId(identifier);
        return true;
    }

    const int32_t status = static_cast<EcoSectorPlanner *>(subobject)->status;
    if (status == 3 || status == 1) {
        unknownCounter = 1;
        registry->MarkKindBNodesWithLinkedId(identifier);
    }
    if (static_cast<EcoSectorPlanner *>(subobject)->status == 0) {
        unknownCounter = 2;
        state = 1;
    }
    return false;
}

bool CC_THISCALL S4R_EcoStockRecord_PlanStock(EcoStockRecord *self)
{
    const bool result = self->PlanStock();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */

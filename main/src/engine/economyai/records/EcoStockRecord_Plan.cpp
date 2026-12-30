/*
 * EcoStockRecord_Plan.cpp - 0x19808450, slot 3 of EcoStockRecord. Names are guesses. The subobject at +0x48 an EcoSectorPlanner; the first of the slots at +0x4C is the code
 * of what has to be there first. The exception frame of the original is not reproduced.
 */
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoDemandRecord.hpp"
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

/* the phases of a transfer record that the slot acts on */
constexpr int32_t kTransferPhaseStarted = 1;
constexpr int32_t kTransferPhaseNotifying = 2;

/* a point in cells to sixteenths of a cell, at the middle of the cell */
constexpr uint32_t kMiddleOfCell = 0x80008u;

} /* namespace */

/* 0x19808450 (thiscall, no arguments; ret 0; returns al: 1 only when a node was inserted) */
bool EcoStockRecord::Execute()
{
    EcoSectorStorage *const storage = owner;
    EcoNodeRegistry *const registry = reinterpret_cast<EcoNodeRegistry *>(storage);
    subobject->configuredValue = id;

    if (zeroedSlots[0] != 0) {
        EcoTransferRecord *const transfer =
            reinterpret_cast<EcoTransferRecord *>(registry->FindKindCNodeByField2C(zeroedSlots[0]));
        if (transfer == nullptr) {
            void *const block = operator new(sizeof(EcoTransferRecord));
            EcoTransferRecord *const created =
                block != nullptr ? ::new (block) EcoTransferRecord(static_cast<uint32_t>(zeroedSlots[0])) : nullptr;
            storage->AddRecord(created);
            return false;
        }
        const int32_t phase = transfer->phase;
        if (phase == kTransferPhaseNotifying && flagByte == 0) {
            const int32_t point = subobject->TargetPointOfProduct(
                thirdArgument, fourthArgument, fifthArgument, sixthArgument, seventhArgument);
            transfer->QueueCellsAroundTargets(
                zeroedSlots[0], static_cast<int32_t>((static_cast<uint32_t>(point) << 4) + kMiddleOfCell));
            flagByte = 1;
            continueScanFlag = 1;
            return false;
        }
        if (phase == kTransferPhaseStarted) {
            /* no null check of the record, as in the original */
            /* +0x40 of the record found: the mode of a demand record */
            static_cast<EcoDemandRecord *>(storage->FindRecordById(registry->FollowKindBChainId(id)))->mode = 1;
            return false;
        }
    }

    if (!registry->NoUnclaimedKindBNodeWith(id)) {
        continueScanFlag = 1;
        return false;
    }

    subobject->status = 0;
    const int32_t node = reinterpret_cast<EcoActionQueue *>(subobject)->InsertNode(
        thirdArgument, fourthArgument, fifthArgument, sixthArgument, seventhArgument);
    pendingObject = reinterpret_cast<void *>(static_cast<uintptr_t>(node));

    if (node != 0) {
        unknownCounter = 2;
        subKind = 1;
        registry->MarkKindBNodesWithLinkedId(id);
        return true;
    }

    const int32_t status = subobject->status;
    if (status == 3 || status == 1) {
        unknownCounter = 1;
        registry->MarkKindBNodesWithLinkedId(id);
    }
    if (subobject->status == 0) {
        unknownCounter = 2;
        subKind = 1;
    }
    return false;
}

} /* namespace engine::economyai */

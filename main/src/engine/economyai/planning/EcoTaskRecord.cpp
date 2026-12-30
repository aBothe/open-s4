/*
 * EcoTaskRecord.cpp - the record of kind 5 of EconomyAI.dll (see EcoTaskRecord.hpp). Review is in EcoTaskRecord_Recompute.cpp.
 * The exception frames of the listings are not reproduced.
 */
#include "msvc6.h"
#include "engine/economyai/records/EcoTransferRecord.hpp"
#include "engine/economyai/nodes/EcoNode.hpp"
#include "engine/economyai/nodes/EcoNodeList.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/planning/EcoTaskRecord.hpp"
#include "engine/economyai/records/EcoAllocatedRecord.hpp"
#include "engine/economyai/records/EcoRateRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"

namespace engine::economyai {

/* 0x19806DB0 (thiscall, ret 4; returns this): base constructor; +0x2C = argument; +0x30 = (argument == 0x60 ? 0x28 : 0);
 * [esi]=0x198161F4; +0x10 = 5; +0x14 = 2; +0x38, +0x54, +0x4C, +0x20 = 0; byte +0x58 = 0; +0x5C = 0; +0x60 = 0xC8.
 * The sbb/and/add sequence on the flags of "argument - 0x60" gives 0x28 for 0x60 and 0 for every other argument. */
EcoTaskRecord::EcoTaskRecord(int32_t argument)
{
    this->argument = argument;
    limit = argument == 0x60 ? 0x28 : 0;
    kind = 5;
    subKind = 2;
    wordAt38 = 0;
    ownedObject54 = nullptr;
    ownedBuffer = nullptr;
    storedValue = 0;
    flagByte58 = 0;
    flagAt5C = 0;
    counter = 0xC8;
}

/* 0x19806E10 (thiscall, ret 0): frees what the buffer at +0x4C owns (0x19802C20) and the buffer, deletes the object at +0x54
 * (slot 0, argument 1), clears +0x48. The order of the steps follows the listing. */
EcoTaskRecord::~EcoTaskRecord()
{
    if (ownedBuffer != nullptr) {
        ownedBuffer->Destruct();
        EconomyDelete(ownedBuffer);
    }
    if (ownedObject54 != nullptr)
        delete ownedObject54;
    wordAt48 = 0;
}

/* 0x19807560 (thiscall, no arguments; ret 0; returns al = 1): when the storage holds no kind 7 node, a 0x74-byte EcoGoalPlan is
 * built from (id, 0, argument) (a null block is passed on as it is), added to the storage with AddRecord and its result is
 * stored at +0x20. */
bool EcoTaskRecord::Execute()
{
    if (!reinterpret_cast<EcoNodeRegistry *>(owner)->ContainsKindSevenNode()) {
        void *const block = operator new(sizeof(EcoGoalPlan));
        EcoGoalPlan *const plan = block != nullptr ? ::new (block) EcoGoalPlan(id, 0, argument) : nullptr;
        storedValue = owner->AddRecord(plan);
    }
    return true;
}

/* 0x198075E0 (thiscall, no arguments; ret 0; returns al = 1): mov al,1; ret */
bool EcoTaskRecord::IsReadyToStart()
{
    return true;
}

/* 0x198075F0 (thiscall, no arguments; ret 0; returns al):
 *   node = registry 0x1980FCD0 (+0x50 as the key); when node->phase == 2 { +0x24 = 1; return 0 }; return 1.
 *   The registry is the storage object at +0x28 (EcoNodeRegistry runs on the same object). No null check, as the original. */
bool EcoTaskRecord::TryStart()
{
    const EcoTransferRecord *const node = reinterpret_cast<EcoNodeRegistry *>(owner)->FindKindCNodeByField2C(fieldKey);
    if (node->phase == 2) {
        continueScanFlag = 1;
        return false;
    }
    return true;
}

/* 0x19807710 (thiscall, two arguments: firstValue, secondValue; ret 8; returns al):
 *   list = +0x54; for index in 0 .. list.count - 1: node = list.NodeAtPosition(index) (0x19813FF0); if node != 0 and
 *   firstValue - node.first < 1 and secondValue - node.second < 1 then return true. return false. */
bool EcoTaskRecord::IsCoveredByNodeList(int32_t firstValue, int32_t secondValue) const
{
    const int32_t count = static_cast<int32_t>(ownedObject54->zeroedFieldA);
    for (int32_t index = 0; index < count; ++index) {
        const EcoRateRecord *const node = static_cast<const EcoRateRecord *>(ownedObject54->NodeAtPosition(index));
        if (node == nullptr)
            continue;
        if (firstValue - node->firstValue < 1 && secondValue - node->secondValue < 1)
            return true;
    }
    return false;
}

} /* namespace engine::economyai */

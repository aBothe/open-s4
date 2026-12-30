/*
 * EcoKindFourRecord_AddNextRecord.cpp - 0x19805A90 (vtable 0x198161AC slot 3) and 0x19805E20 of EcoKindFourRecord (see
 * EcoKindFourRecord.hpp). The exception frames of the listing are not reproduced.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/records/EcoKindFourRecord.hpp"
#include "engine/economyai/records/EcoDemandRecord.hpp"
#include "engine/economyai/records/EcoKindRules.hpp"
#include "engine/economyai/records/EcoProductionTable.hpp"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"
#include "engine/economyai/sector/EcoStorageScoring.hpp"

namespace engine::economyai {

namespace {

/* the states of key30 */
constexpr int32_t kSelectedKindState = 1;
constexpr int32_t kStorageValueState = 2;
constexpr int32_t kStorageGoalPlanState = 3;
constexpr int32_t kRegistryGoalPlanState = 4;

/* the second value of the demand records of states 1 and 2; the first value of the goal plan of state 4 */
constexpr int32_t kSelectedKindDemandValue = 3;
constexpr int32_t kStorageDemandValue = 10;
constexpr int32_t kRegistryGoalPlanValue = -5;

constexpr uint32_t kDemandAllocationSize = 0x70;
constexpr uint32_t kGoalPlanAllocationSize = 0x74;

/* the switch of 0x19805A90 (byte table 0x19805C8C): the code of the goal plans for key34 */
int32_t GoalPlanCodeForKey(int32_t key34)
{
    switch (key34) {
    case 7:
        return 0x70;
    case 11:
        return 0;
    case 14:
        return 0x30;
    case 20:
    case 34:
        return 0x10;
    case 32:
        return 0x60;
    case 33:
        return 0x40;
    case 35:
        return -6;
    default:
        return -4;
    }
}

} /* namespace */

/* 0x19805A90 (thiscall, no arguments; ret 0; returns al): adds the record of the state key30 and stores its id in storedValue.
 * State 1 goes to state 2 instead for a selected kind (subKind is then not written). States 3 and 4 go back to 1 and answer
 * false while the list has a node of kind 7. A failed allocation passes a null record to AddRecord, as the original does. */
bool EcoKindFourRecord::AddNextRecord()
{
    const int32_t goalPlanCode = GoalPlanCodeForKey(key34);
    value38 = 0;

    EcoSectorRecord *record = nullptr;
    switch (key30) {
    case kSelectedKindState: {
        if (IsSelectedKind(key34) != 0) {
            key30 = kStorageValueState;
            return true;
        }
        void *const block = EconomyNew(kDemandAllocationSize);
        if (block != nullptr)
            record = reinterpret_cast<EcoSectorRecord *>(
                static_cast<EcoDemandRecord *>(block)->Construct(id, kSelectedKindDemandValue, key34, 0, 0, 0));
        break;
    }
    case kStorageValueState: {
        const int32_t point = owner->AveragePointForCode(key34);
        void *const block = EconomyNew(kDemandAllocationSize);
        if (block != nullptr)
            record = reinterpret_cast<EcoSectorRecord *>(
                static_cast<EcoDemandRecord *>(block)->Construct(id, kStorageDemandValue, key34, 0, point, 0));
        break;
    }
    case kStorageGoalPlanState: {
        if (reinterpret_cast<EcoNodeRegistry *>(owner)->ContainsKindSevenNode()) {
            key30 = kSelectedKindState;
            return false;
        }
        void *const block = EconomyNew(kGoalPlanAllocationSize);
        if (block != nullptr)
            record = reinterpret_cast<EcoSectorRecord *>(static_cast<EcoGoalPlan *>(block)->Construct(id, 0, goalPlanCode));
        break;
    }
    case kRegistryGoalPlanState: {
        if (reinterpret_cast<EcoNodeRegistry *>(owner)->ContainsKindSevenNode()) {
            key30 = kSelectedKindState;
            return false;
        }
        void *const block = EconomyNew(kGoalPlanAllocationSize);
        if (block != nullptr)
            record = reinterpret_cast<EcoSectorRecord *>(
                static_cast<EcoGoalPlan *>(block)->ConstructFromStorage(kRegistryGoalPlanValue, owner));
        break;
    }
    default:
        subKind = 1;
        return true;
    }

    storedValue = owner->AddRecord(record);
    subKind = 1;
    return true;
}

/* 0x19805E20 (thiscall, one argument that is not read; ret 4; returns eax): key2C takes TotalForKey(key34). The product id that
 * 0x19809C30 finds is not used. The listing also frees an empty vector (operator delete of null). */
int32_t EcoKindFourRecord::StoreKeyTotal(int32_t unusedArgument)
{
    key2C = 0;
    EcoProductionTable::FindNthProductIdByMatchKey(key34, 0, owner->kind);
    const int32_t total = EcoStorageScoring::TotalForKey(*owner, key34);
    key2C = total;
    EconomyDelete(nullptr);
    return total;
}

/* ---- thunks: original calling convention and ret N ---- */

bool CC_THISCALL S4R_EcoKindFourRecord_AddNextRecord(EcoKindFourRecord *self)
{
    const bool result = self->AddNextRecord();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_EcoKindFourRecord_StoreKeyTotal(EcoKindFourRecord *self, int32_t unusedArgument)
{
    const int32_t result = self->StoreKeyTotal(unusedArgument);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */

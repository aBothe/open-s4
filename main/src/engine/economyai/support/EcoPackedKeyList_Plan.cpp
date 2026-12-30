/*
 * EcoPackedKeyList_Plan.cpp - the constructor (0x19804440) and slot 2 (0x19804540) of EcoPackedKeyList. The exception frame of
 * slot 2 is not reproduced.
 */
#include "msvc6.h"
#include "util/DwordVector.hpp"
#include "game/ecosector/IAIEcoManager.hpp"
#include "engine/economyai/support/EcoPackedKeyList.hpp"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/nodes/EcoListNode.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

constexpr uintptr_t kPackedKeyListVtableAddress = 0x19816158u;

constexpr int32_t kPlanStateIdle = 0;
constexpr int32_t kPlanStateRequested = 1;
constexpr int32_t kTicksAfterPlan = 0x1F4;
/* a requested plan is only made while fewer ticks than this are left */
constexpr int32_t kPlanTickLimit = 0x1EA;
constexpr int32_t kIdleTickLimit = 0x0A;

} /* namespace */

/* 0x19804440 (thiscall, ret 0; eax = this) */
EcoPackedKeyList *EcoPackedKeyList::Construct()
{
    reinterpret_cast<EcoListNode *>(this)->Construct();
    allocator = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
    begin = nullptr;
    end = nullptr;
    capacityEnd = nullptr;
    unmappedWordAt2C = 0;
    ticksUntilNextPlan = 0;
    planArgumentIndex = 0;
    vtable = reinterpret_cast<void *>(kPackedKeyListVtableAddress);
    kind = 6;
    subKind = 2;
    planState = 2;
    planArguments[0] = 0x10;
    planArguments[1] = 0x60;
    planArguments[2] = 0x20;
    planArguments[3] = 0x30;
    planArguments[4] = 0x70;
    planArguments[5] = -3;
    planArguments[6] = -4;
    planRequested = 1;
    return this;
}

/* 0x19804540 (thiscall, ret 0). The compares of ticksUntilNextPlan and planArgumentIndex are signed. */
uint32_t EcoPackedKeyList::UpdateAndPlan()
{
    static_assert(offsetof(util::DwordVector, first) == 4, "the vector at the allocator byte");
    util::DwordVector *keys = reinterpret_cast<util::DwordVector *>(&allocator);
    keys->last = keys->first;
    owner->parent->evaluatorObject->Slot64(keys);

    if (planState != kPlanStateIdle) {
        if (planState == kPlanStateRequested) {
            planRequested = 1;
            planArgumentIndex = static_cast<int32_t>(static_cast<uint32_t>(planArgumentIndex) + 1u);
            if (planArgumentIndex > 4)
                planArgumentIndex = 0;
        }
        if (planRequested != 0 && ticksUntilNextPlan < kPlanTickLimit &&
            !reinterpret_cast<EcoNodeRegistry *>(owner)->ContainsKindSevenNode()) {
            EcoGoalPlan *plan = nullptr;
            void *block = EconomyNew(0x74u);
            if (block != nullptr)
                plan = static_cast<EcoGoalPlan *>(block)->Construct(id, 0, planArguments[planArgumentIndex]);
            lastPlanId = owner->AddRecord(reinterpret_cast<EcoSectorRecord *>(plan));
            planState = kPlanStateIdle;
            ticksUntilNextPlan = kTicksAfterPlan;
            planRequested = 0;
        }
    } else if (ticksUntilNextPlan < kIdleTickLimit) {
        planState = kPlanStateRequested;
        planRequested = 1;
        ticksUntilNextPlan = kTicksAfterPlan;
        planArgumentIndex = static_cast<int32_t>(static_cast<uint32_t>(planArgumentIndex) + 1u);
    }

    ticksUntilNextPlan = static_cast<int32_t>(static_cast<uint32_t>(ticksUntilNextPlan) - 1u);
    return static_cast<uint32_t>(ticksUntilNextPlan) & 0xFFFFFF00u;
}

EcoPackedKeyList *CC_THISCALL S4R_EcoPackedKeyList_Construct(EcoPackedKeyList *self)
{
    EcoPackedKeyList *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_EcoPackedKeyList_UpdateAndPlan(EcoPackedKeyList *self)
{
    const uint32_t result = self->UpdateAndPlan();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */

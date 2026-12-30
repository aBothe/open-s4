/*
 * EcoPackedKeyList_Plan.cpp - the constructor (0x19804440) and slot 2 (0x19804540) of EcoPackedKeyList. The exception frame of
 * slot 2 is not reproduced.
 */
#include "msvc6.h"
#include "util/DwordVector.hpp"
#include "game/ecosector/IAIEcoManager.hpp"
#include "engine/economyai/support/EcoPackedKeyList.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/sector/EcoSectorParent.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

constexpr int32_t kPlanStateIdle = 0;
constexpr int32_t kPlanStateRequested = 1;
constexpr int32_t kTicksAfterPlan = 0x1F4;
/* a requested plan is only made while fewer ticks than this are left */
constexpr int32_t kPlanTickLimit = 0x1EA;
constexpr int32_t kIdleTickLimit = 0x0A;

} /* namespace */

/* 0x19804440 (thiscall, ret 0; eax = this) */
EcoPackedKeyList::EcoPackedKeyList()
{
    allocator = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
    begin = nullptr;
    end = nullptr;
    capacityEnd = nullptr;
    unmappedWordAt2C = 0;
    ticksUntilNextPlan = 0;
    planArgumentIndex = 0;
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
}

/* 0x19804540 (thiscall, ret 0). The compares of ticksUntilNextPlan and planArgumentIndex are signed. */
bool EcoPackedKeyList::Review()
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
            void *const block = operator new(sizeof(EcoGoalPlan));
            EcoGoalPlan *const plan =
                block != nullptr ? ::new (block) EcoGoalPlan(id, 0, planArguments[planArgumentIndex]) : nullptr;
            storedValue = owner->AddRecord(plan);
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
    /* the listing returns the counter with al cleared */
    return false;
}

} /* namespace engine::economyai */

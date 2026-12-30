/*
 * EcoGoalPlan_Registry.cpp - slot 5 of EcoGoalPlan (0x19804FE0, see EcoGoalPlan.hpp). The owner (+0x28) is
 * read as the EcoNodeRegistry of the sector storage (the registry's list pointer is its +0x04, the same as the storage's records).
 */
#include "msvc6.h"
#include "engine/economyai/planning/EcoGoalPlan.hpp"
#include "engine/economyai/nodes/EcoNodeRegistry.hpp"
#include "engine/economyai/sector/EcoSectorStorage.hpp"

namespace engine::economyai {

namespace {

/* the plan states the step tests (the value of the word at +0x6C) */
constexpr int32_t kPlanStateOne = 1;
constexpr int32_t kPlanStateTwo = 2;

/* the flag passed to SetNodeStateFromFlag for each state */
constexpr uint8_t kFlagClearNodeState = 0;
constexpr uint8_t kFlagSetNodeState = 1;

} /* namespace */

/* 0x19804FE0 (thiscall, no arguments; ret 0; returns al = 0):
 *   state = [+0x6C]
 *   if state == 1: if [+0x20] != 0 { registry.SetNodeStateFromFlag([+0x20], 0); [+0x20] = 0; [+0x14] = 3 }
 *   if state == 2: if [+0x20] != 0 { registry.SetNodeStateFromFlag([+0x20], 1) }; [+0x14] = 3
 *   otherwise nothing changes. */
bool EcoGoalPlan::TryStart()
{
    EcoNodeRegistry *registry = reinterpret_cast<EcoNodeRegistry *>(owner);
    if (planState == kPlanStateOne) {
        if (storedValue == 0)
            return false;
        registry->SetNodeStateFromFlag(storedValue, kFlagClearNodeState);
        storedValue = 0;
        subKind = kExcludedSubKind;
        return false;
    }
    if (planState == kPlanStateTwo) {
        if (storedValue != 0)
            registry->SetNodeStateFromFlag(storedValue, kFlagSetNodeState);
        subKind = kExcludedSubKind;
    }
    return false;
}

} /* namespace engine::economyai */

/*
 * EcoGoalPlan_Registry.cpp - the registry-node state step of EcoGoalPlan (0x19804FE0, see EcoGoalPlan.hpp). The owner (+0x28) is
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

/* the +0x14 value the step leaves behind */
constexpr int32_t kPlanRetiredSubKind = 3;

/* the flag passed to SetNodeStateFromFlag for each state */
constexpr uint8_t kFlagClearNodeState = 0;
constexpr uint8_t kFlagSetNodeState = 1;

} /* namespace */

/* 0x19804FE0 (thiscall, no arguments; ret 0; returns al = 0):
 *   state = [+0x6C]
 *   if state == 1: if [+0x20] != 0 { registry.SetNodeStateFromFlag([+0x20], 0); [+0x20] = 0; [+0x14] = 3 }
 *   if state == 2: if [+0x20] != 0 { registry.SetNodeStateFromFlag([+0x20], 1) }; [+0x14] = 3
 *   otherwise nothing changes. */
bool EcoGoalPlan::ApplyRegistryNodeState()
{
    EcoNodeRegistry *registry = reinterpret_cast<EcoNodeRegistry *>(owner);
    if (unmappedWordAt6C == kPlanStateOne) {
        if (firstArgument == 0)
            return false;
        registry->SetNodeStateFromFlag(firstArgument, kFlagClearNodeState);
        firstArgument = 0;
        initialCode14 = kPlanRetiredSubKind;
        return false;
    }
    if (unmappedWordAt6C == kPlanStateTwo) {
        if (firstArgument != 0)
            registry->SetNodeStateFromFlag(firstArgument, kFlagSetNodeState);
        initialCode14 = kPlanRetiredSubKind;
    }
    return false;
}

/* ---- thunk: original calling convention and ret N ---- */

bool CC_THISCALL S4R_EcoGoalPlan_ApplyRegistryNodeState(EcoGoalPlan *self)
{
    const bool result = self->ApplyRegistryNodeState();
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */

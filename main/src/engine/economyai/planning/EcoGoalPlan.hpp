/*
 * EcoGoalPlan.hpp - the record of kind 7 of EconomyAI.dll (vtable 0x19816170 of the original). The class name is a guess. The
 * constructor takes three arguments; their meaning is not known, so they are named by position.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOGOALPLAN_HPP
#define S4R_ENGINE_ECONOMYAI_ECOGOALPLAN_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/planning/EcoPointEntryVector.hpp"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoAllocatedRecord;

class EcoGoalPlan final : public EcoSectorRecord {
public:
    /* 0x19804740 (thiscall, three arguments; ret 0xC; returns this): constructor. The first argument is kept in storedValue. */
    EcoGoalPlan(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument);
    /* 0x198047D0 (thiscall, two arguments: firstValue (stored at +0x58), the storage; ret 8; returns this): the second
     * constructor; for firstValue -5 it builds a candidate list (see EcoGoalPlan_ConstructFromStorage.cpp) */
    EcoGoalPlan(int32_t firstValue, EcoSectorStorage *storage);
    /* 0x19804A10 (destructor body; slot 0 is 0x198047B0): deletes the candidate list, then frees the entry blocks of the
     * second and the first vector */
    ~EcoGoalPlan() override;

    /* 0x19804B10 (slot 2, returns al): adds budget estimates for the entries of one of the two vectors to the candidate list,
     * or, when both are empty, has the eco manager fill one (slot 63 or 47) */
    bool Review() override;
    /* 0x19804F50 (slot 3, returns 1): adds a demand record of thirdArgument and keeps its id in demandRecordId */
    bool Execute() override;
    /* 0x19804FD0 (slot 4): true */
    bool IsReadyToStart() override;
    /* 0x19804FE0 (slot 5, returns al = 0): planState decides what happens to the registry node id in storedValue. State 1 with
     * an id sets that node's state to 0, clears the id and retires the plan; state 2 sets the node's state to 1 when there is an
     * id and retires the plan. Other states change nothing. */
    bool TryStart() override;

    EcoAllocatedRecord *candidates;          /* +0x2C: the estimates, ordered by score */
    EcoPointEntryVector firstVector;         /* +0x30: filled by the eco manager's slot 47 */
    EcoPointEntryVector secondVector;        /* +0x40: filled by the eco manager's slot 63 */
    int32_t secondArgument;                  /* +0x50 */
    int32_t demandRecordId;                  /* +0x54: set by Execute */
    int32_t thirdArgument;                   /* +0x58 */
    int32_t unmappedWordAt5C;                /* +0x5C: zeroed by the first constructor */
    int32_t unmappedWordAt60;                /* +0x60: zeroed by the first constructor */
    int32_t unmappedWordAt64;                /* +0x64: not written by a constructor */
    int32_t threshold;                       /* +0x68: distance limit of the estimates */
    int32_t planState;                       /* +0x6C */
    uint8_t useSecondVector;                 /* +0x70: set by Review; not written by a constructor */
};

static_assert(offsetof(EcoGoalPlan, candidates) == 0x2C, "EcoGoalPlan::candidates");
static_assert(offsetof(EcoGoalPlan, firstVector) == 0x30, "EcoGoalPlan::firstVector");
static_assert(offsetof(EcoGoalPlan, secondVector) == 0x40, "EcoGoalPlan::secondVector");
static_assert(offsetof(EcoGoalPlan, secondArgument) == 0x50, "EcoGoalPlan::secondArgument");
static_assert(offsetof(EcoGoalPlan, thirdArgument) == 0x58, "EcoGoalPlan::thirdArgument");
static_assert(offsetof(EcoGoalPlan, threshold) == 0x68, "EcoGoalPlan::threshold");
static_assert(offsetof(EcoGoalPlan, planState) == 0x6C, "EcoGoalPlan::planState");
static_assert(offsetof(EcoGoalPlan, useSecondVector) == 0x70, "EcoGoalPlan::useSecondVector");
static_assert(sizeof(EcoGoalPlan) == 0x74, "EcoGoalPlan size");

} /* namespace engine::economyai */

#endif

/*
 * EcoGoalPlan.hpp - an object of EconomyAI.dll with the vtable 0x19816170 (base table 0x198160D0, the vtable slots 1 to 5 are
 * not rebuilt). The class name is a guess. The constructor takes three arguments; their meaning is not known, so they are named
 * by position. The words the constructor zeroes are named unmappedWordAt..; their meaning is not known either.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOGOALPLAN_HPP
#define S4R_ENGINE_ECONOMYAI_ECOGOALPLAN_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoSectorStorage;

class EcoGoalPlan {
public:
    /* 0x19804740 (thiscall, three arguments; ret 0xC; returns this): constructor. Calls the base constructor 0x19802C90 first. */
    EcoGoalPlan *Construct(int32_t firstArgument, int32_t secondArgument, int32_t thirdArgument);
    /* 0x198047D0 (thiscall, two arguments: firstValue (stored at +0x58), the storage; ret 8; returns this): the second
     * constructor; for firstValue -5 it builds a candidate list at +0x2C (see EcoGoalPlan_ConstructFromStorage.cpp) */
    EcoGoalPlan *ConstructFromStorage(int32_t firstValue, EcoSectorStorage *storage);
    /* 0x198047B0 (thiscall, one argument: flags, bit 0 frees the block; ret 4; returns this): deleting destructor */
    void *DeletingDestructor(uint32_t flags);
    /* 0x19804A10 (thiscall, no arguments; ret 0): destructor body. Sets the vptr to 0x19816170, deletes the object at +0x2C
     * through its vtable slot 0 (flag 1) when it is not null, frees the two 12-byte-entry blocks at +0x44 and +0x34 and clears
     * their words, then stores the base vtable 0x198160D0. The copy loops of the listing compare a value with itself and never
     * run. */
    void DestructorBody();
    /* 0x19804FE0 (thiscall, no arguments; ret 0; returns al = 0): the plan's state at +0x6C decides what happens to the registry
     * node id at +0x20. State 1 with an id sets that node's state to 0 and clears the id; state 2 with an id sets it to 1 and keeps
     * the id; both states then set +0x14 to 3, except state 1 without an id, which changes nothing. Other states change nothing. */
    bool ApplyRegistryNodeState();

    void *vtable;                                       /* +0x00: 0x19816170 */
    uint8_t unmappedBeforeInitialCode10[0x10 - sizeof(void *)];
    int32_t initialCode10;                              /* +0x10: 7 after Construct, meaning unknown */
    int32_t initialCode14;                              /* +0x14: 2 after Construct, meaning unknown */
    uint8_t unmappedBeforeFirstArgument[0x20 - 0x18];
    int32_t firstArgument;                              /* +0x20 */
    uint8_t unmappedBeforeOwner[0x28 - 0x24];
    EcoSectorStorage *owner;                            /* +0x28: the owner the record was added to (EcoSectorRecord::owner) */
    int32_t unmappedWordAt2C;                           /* +0x2C: zeroed by Construct */
    uint8_t firstArgumentLowByte;                       /* +0x30 */
    uint8_t unmappedBeforeWordAt34[0x34 - 0x31];
    int32_t unmappedWordAt34;                           /* +0x34: zeroed by Construct */
    int32_t unmappedWordAt38;                           /* +0x38: zeroed by Construct */
    int32_t unmappedWordAt3C;                           /* +0x3C: zeroed by Construct */
    uint8_t firstArgumentLowByteCopy;                   /* +0x40: the low byte of firstArgument, as Construct stores it */
    uint8_t unmappedBeforeWordAt44[0x44 - 0x41];
    int32_t unmappedWordAt44;                           /* +0x44: zeroed by Construct */
    int32_t unmappedWordAt48;                           /* +0x48: zeroed by Construct */
    int32_t unmappedWordAt4C;                           /* +0x4C: zeroed by Construct */
    int32_t secondArgument;                             /* +0x50 */
    uint8_t unmappedBeforeThirdArgument[0x58 - 0x54];
    int32_t thirdArgument;                              /* +0x58 */
    int32_t unmappedWordAt5C;                           /* +0x5C: zeroed by Construct */
    int32_t unmappedWordAt60;                           /* +0x60: zeroed by Construct */
    uint8_t unmappedBeforeWordAt68[0x68 - 0x64];
    int32_t unmappedWordAt68;                           /* +0x68: zeroed by Construct */
    int32_t unmappedWordAt6C;                           /* +0x6C: zeroed by Construct */
};

static_assert(offsetof(EcoGoalPlan, vtable) == 0x00, "EcoGoalPlan::vtable");
static_assert(offsetof(EcoGoalPlan, owner) == 0x28, "EcoGoalPlan::owner");
static_assert(offsetof(EcoGoalPlan, initialCode10) == 0x10, "EcoGoalPlan::initialCode10");
static_assert(offsetof(EcoGoalPlan, initialCode14) == 0x14, "EcoGoalPlan::initialCode14");
static_assert(offsetof(EcoGoalPlan, firstArgument) == 0x20, "EcoGoalPlan::firstArgument");
static_assert(offsetof(EcoGoalPlan, firstArgumentLowByte) == 0x30, "EcoGoalPlan::firstArgumentLowByte");
static_assert(offsetof(EcoGoalPlan, firstArgumentLowByteCopy) == 0x40, "EcoGoalPlan::firstArgumentLowByteCopy");
static_assert(offsetof(EcoGoalPlan, secondArgument) == 0x50, "EcoGoalPlan::secondArgument");
static_assert(offsetof(EcoGoalPlan, thirdArgument) == 0x58, "EcoGoalPlan::thirdArgument");
static_assert(offsetof(EcoGoalPlan, unmappedWordAt6C) == 0x6C, "EcoGoalPlan::unmappedWordAt6C");

/* hook thunks of EcoGoalPlan (original calling convention, ret N as the listing) */
EcoGoalPlan *CC_THISCALL S4R_EcoGoalPlan_Construct(EcoGoalPlan *self, int32_t firstArgument, int32_t secondArgument,
                                                   int32_t thirdArgument);
EcoGoalPlan *CC_THISCALL S4R_EcoGoalPlan_ConstructFromStorage(EcoGoalPlan *self, int32_t firstValue, EcoSectorStorage *storage);
void *CC_THISCALL S4R_EcoGoalPlan_DeletingDestructor(EcoGoalPlan *self, uint32_t flags);
bool CC_THISCALL S4R_EcoGoalPlan_ApplyRegistryNodeState(EcoGoalPlan *self);
void CC_THISCALL S4R_EcoGoalPlan_DestructorBody(EcoGoalPlan *self);

} /* namespace engine::economyai */

#endif

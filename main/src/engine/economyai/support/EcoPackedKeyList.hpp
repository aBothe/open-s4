/*
 * EcoPackedKeyList.hpp - an object of EconomyAI.dll with the vtable 0x19816158 (base table 0x198160D0) that holds a dword list
 * (begin, end, capacity end) of packed keys. The class name is a guess from the list operations. It is a record of the sector
 * storage (kind 6, the layout of EcoSectorRecord): slot 2 refreshes the list and plans an EcoGoalPlan from time to time.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPACKEDKEYLIST_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPACKEDKEYLIST_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoSectorStorage;

class EcoPackedKeyList {
public:
    /* 0x19804440 (thiscall, no arguments; ret 0; returns this): constructor. The allocator byte of the key vector is the
     * uninitialised local of the listing, which holds the top byte of this (the pushed ecx). */
    EcoPackedKeyList *Construct();
    /* 0x19804540 (slot 2; thiscall, no arguments; ret 0; al = 0, the rest of eax is the new ticksUntilNextPlan): empties the key
     * vector and has the eco manager fill it (slot 64), then counts down to the next EcoGoalPlan and adds it to the owner. */
    uint32_t UpdateAndPlan();
    /* 0x198044C0 (thiscall, one argument: flags, bit 0 frees the block; ret 4; returns this): deleting destructor */
    void *DeletingDestructor(uint32_t flags);
    /* 0x198044E0 (thiscall, ret 0): destructor body. Frees the list block, clears begin, end and capacity end, stores the base
     * vtable. (The loop that copies the entries between end and begin in the listing runs zero times.) */
    void DestructorBody();
    /* 0x198046A0 (thiscall, two arguments: the low and the high 16 bits of the key; ret 8; returns bool): true when the list
     * holds the key (highPart << 16) + lowPart */
    bool ContainsPackedKey(int32_t lowPart, int32_t highPart);
    /* 0x19804670 (thiscall, ret 0; returns false): vtable slot 3; the name is a guess (constant result) */
    bool ReturnsFalseSlotThree();
    /* 0x19804680 (thiscall, ret 0; returns true): vtable slot 4; the name is a guess (constant result) */
    bool ReturnsTrueSlotFour();
    /* 0x19804690 (thiscall, ret 0; returns true): vtable slot 5; the name is a guess (constant result) */
    bool ReturnsTrueSlotFive();

    void *vtable;                               /* +0x00: 0x19816158 */
    uint8_t unmappedBeforeId[0x0C - sizeof(void *)];
    int32_t id;                                 /* +0x0C: EcoSectorRecord::id */
    int32_t kind;                               /* +0x10: 6 */
    int32_t subKind;                            /* +0x14: 2 */
    uint8_t unmappedBeforeLastPlanId[0x20 - 0x18];
    int32_t lastPlanId;                         /* +0x20: the id AddRecord gave the last plan */
    uint8_t unmappedBeforeOwner[0x28 - 0x24];
    EcoSectorStorage *owner;                    /* +0x28 */
    int32_t unmappedWordAt2C;                   /* +0x2C: zeroed by Construct */
    uint8_t unmappedBeforeAllocator[0x34 - 0x30];
    uint8_t allocator;                          /* +0x34: the allocator byte of the vector formed with begin, end, capacityEnd */
    uint8_t unmappedBeforeBegin[0x38 - 0x35];
    int32_t *begin;                             /* +0x38 */
    int32_t *end;                               /* +0x3C */
    int32_t *capacityEnd;                       /* +0x40 */
    int32_t planState;                          /* +0x44: 2 after Construct, then 1 and 0 */
    int32_t ticksUntilNextPlan;                 /* +0x48 */
    uint8_t planRequested;                      /* +0x4C */
    uint8_t unmappedBeforePlanArgumentIndex[0x50 - 0x4D];
    int32_t planArgumentIndex;                  /* +0x50 */
    int32_t planArguments[7];                   /* +0x54: third argument of the EcoGoalPlan, chosen by planArgumentIndex */
};

static_assert(offsetof(EcoPackedKeyList, vtable) == 0x00, "EcoPackedKeyList::vtable");
static_assert(offsetof(EcoPackedKeyList, id) == 0x0C, "EcoPackedKeyList::id");
static_assert(offsetof(EcoPackedKeyList, lastPlanId) == 0x20, "EcoPackedKeyList::lastPlanId");
static_assert(offsetof(EcoPackedKeyList, owner) == 0x28, "EcoPackedKeyList::owner");
static_assert(offsetof(EcoPackedKeyList, allocator) == 0x34, "EcoPackedKeyList::allocator");
static_assert(offsetof(EcoPackedKeyList, planState) == 0x44, "EcoPackedKeyList::planState");
static_assert(offsetof(EcoPackedKeyList, planArgumentIndex) == 0x50, "EcoPackedKeyList::planArgumentIndex");
static_assert(sizeof(EcoPackedKeyList) == 0x70, "EcoPackedKeyList size");
static_assert(offsetof(EcoPackedKeyList, begin) == 0x38, "EcoPackedKeyList::begin");
static_assert(offsetof(EcoPackedKeyList, end) == 0x3C, "EcoPackedKeyList::end");
static_assert(offsetof(EcoPackedKeyList, capacityEnd) == 0x40, "EcoPackedKeyList::capacityEnd");

/* hook thunks of EcoPackedKeyList (original calling convention, ret N as the listing) */
EcoPackedKeyList *CC_THISCALL S4R_EcoPackedKeyList_Construct(EcoPackedKeyList *self);
uint32_t CC_THISCALL S4R_EcoPackedKeyList_UpdateAndPlan(EcoPackedKeyList *self);
void *CC_THISCALL S4R_EcoPackedKeyList_DeletingDestructor(EcoPackedKeyList *self, uint32_t flags);
void CC_THISCALL S4R_EcoPackedKeyList_DestructorBody(EcoPackedKeyList *self);
bool CC_THISCALL S4R_EcoPackedKeyList_ContainsPackedKey(EcoPackedKeyList *self, int32_t lowPart, int32_t highPart);
bool CC_THISCALL S4R_EcoPackedKeyList_ReturnsFalseSlotThree(EcoPackedKeyList *self);
bool CC_THISCALL S4R_EcoPackedKeyList_ReturnsTrueSlotFour(EcoPackedKeyList *self);
bool CC_THISCALL S4R_EcoPackedKeyList_ReturnsTrueSlotFive(EcoPackedKeyList *self);

} /* namespace engine::economyai */

#endif

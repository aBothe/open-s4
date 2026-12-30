/*
 * EcoPackedKeyList.hpp - the record of kind 6 of EconomyAI.dll (vtable 0x19816158 of the original). It holds a dword list
 * (begin, end, capacity end) of packed keys; the class name is a guess from the list operations. Slot 2 refreshes the list and
 * plans an EcoGoalPlan from time to time.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPACKEDKEYLIST_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPACKEDKEYLIST_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoPackedKeyList final : public EcoSectorRecord {
public:
    /* 0x19804440 (thiscall, no arguments; ret 0; returns this): constructor. The allocator byte of the key vector is the
     * uninitialised local of the listing, which holds the top byte of this (the pushed ecx). */
    EcoPackedKeyList();
    /* 0x198044E0 (destructor body; slot 0 is 0x198044C0): frees the list block and clears begin, end and capacity end. (The
     * loop that copies the entries between end and begin in the listing runs zero times.) */
    ~EcoPackedKeyList() override;

    /* 0x19804540 (slot 2; al = 0): empties the key vector and has the eco manager fill it (slot 64), then counts down to the
     * next EcoGoalPlan and adds it to the owner */
    bool Review() override;
    /* 0x19804670 (slot 3): false */
    bool Execute() override;
    /* 0x19804680 (slot 4): true */
    bool IsReadyToStart() override;
    /* 0x19804690 (slot 5): true */
    bool TryStart() override;

    /* 0x198046A0 (thiscall, two arguments: the low and the high 16 bits of the key; ret 8; returns bool): true when the list
     * holds the key (highPart << 16) + lowPart */
    bool ContainsPackedKey(int32_t lowPart, int32_t highPart) const;
    /* 0x198046E0 (thiscall, one argument (the record that asks); ret 4; returns al): zeroes +0x2C and walks the owner's record
     * list: a kind 7 record other than the argument, or a kind 9 record of the product 0x2E or 0x2F, gives false */
    bool IsNotBlockedBy(const EcoSectorRecord *other);

    int32_t unmappedWordAt2C;                   /* +0x2C: zeroed by the constructor and by IsNotBlockedBy */
    uint8_t unmappedBeforeAllocator[0x34 - 0x30];
    uint8_t allocator;                          /* +0x34: the allocator byte of the vector formed with begin, end, capacityEnd */
    uint8_t unmappedBeforeBegin[0x38 - 0x35];
    int32_t *begin;                             /* +0x38 */
    int32_t *end;                               /* +0x3C */
    int32_t *capacityEnd;                       /* +0x40 */
    int32_t planState;                          /* +0x44: 2 after the constructor, then 1 and 0 */
    int32_t ticksUntilNextPlan;                 /* +0x48 */
    uint8_t planRequested;                      /* +0x4C */
    uint8_t unmappedBeforePlanArgumentIndex[0x50 - 0x4D];
    int32_t planArgumentIndex;                  /* +0x50 */
    int32_t planArguments[7];                   /* +0x54: third argument of the EcoGoalPlan, chosen by planArgumentIndex */
};

static_assert(offsetof(EcoPackedKeyList, allocator) == 0x34, "EcoPackedKeyList::allocator");
static_assert(offsetof(EcoPackedKeyList, begin) == 0x38, "EcoPackedKeyList::begin");
static_assert(offsetof(EcoPackedKeyList, end) == 0x3C, "EcoPackedKeyList::end");
static_assert(offsetof(EcoPackedKeyList, capacityEnd) == 0x40, "EcoPackedKeyList::capacityEnd");
static_assert(offsetof(EcoPackedKeyList, planState) == 0x44, "EcoPackedKeyList::planState");
static_assert(offsetof(EcoPackedKeyList, planArgumentIndex) == 0x50, "EcoPackedKeyList::planArgumentIndex");
static_assert(sizeof(EcoPackedKeyList) == 0x70, "EcoPackedKeyList size");

} /* namespace engine::economyai */

#endif

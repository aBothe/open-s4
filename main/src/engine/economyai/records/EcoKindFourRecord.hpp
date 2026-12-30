/*
 * EcoKindFourRecord.hpp - the record of kind 4 of EconomyAI.dll (vtable 0x198161AC of the original). The class name is a guess
 * from the kind. Slot 3 is in EcoKindFourRecord_AddNextRecord.cpp, slot 5 in EcoKindFourRecord_AdvanceState.cpp.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKINDFOURRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKINDFOURRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoKindFourRecord final : public EcoSectorRecord {
public:
    /* 0x198059D0 (thiscall, two arguments; ret 8; returns this) */
    EcoKindFourRecord(int32_t firstArgumentValue, int32_t secondArgumentValue);

    /* 0x19805A50 (slot 2): decrements the countdown. While it stays above 0 the answer is false. Otherwise the countdown
     * restarts at 5 and the answer is whether 0x19805DF0(firstArgument) > 0x19805E20(firstArgument). */
    bool Review() override;
    /* 0x19805A90 (slot 3; the name of the class's old method was AddNextRecord) */
    bool Execute() override;
    /* 0x19805CC0 (slot 4): true */
    bool IsReadyToStart() override;
    /* 0x19805CD0 (slot 5): reads the kind 3 record of the owner, then steps the state (1 to 4) by value38 (1 or 2). The
     * fallback when no step applies: value38 becomes 1 when the record of storedValue is missing. */
    bool TryStart() override;

    /* 0x19805E20 (thiscall, one argument that is not read; ret 4; returns eax): sets keyTotal to the total for firstArgument */
    int32_t StoreKeyTotal(int32_t unusedArgument);
    /* 0x19805DF0 (thiscall, one argument: key; ret 4; returns eax): the entry of the economy object for the key */
    int32_t LookupKindEntry(int32_t key);

    int32_t keyTotal;       /* +0x2C: the result of StoreKeyTotal */
    int32_t state;          /* +0x30: 1 to 4 */
    int32_t firstArgument;  /* +0x34 */
    int32_t value38;        /* +0x38 */
    int32_t countdown;      /* +0x3C */
    int32_t secondArgument; /* +0x40 */
};

static_assert(offsetof(EcoKindFourRecord, keyTotal) == 0x2C, "EcoKindFourRecord::keyTotal");
static_assert(offsetof(EcoKindFourRecord, state) == 0x30, "EcoKindFourRecord::state");
static_assert(offsetof(EcoKindFourRecord, firstArgument) == 0x34, "EcoKindFourRecord::firstArgument");
static_assert(offsetof(EcoKindFourRecord, value38) == 0x38, "EcoKindFourRecord::value38");
static_assert(offsetof(EcoKindFourRecord, countdown) == 0x3C, "EcoKindFourRecord::countdown");
static_assert(offsetof(EcoKindFourRecord, secondArgument) == 0x40, "EcoKindFourRecord::secondArgument");
static_assert(sizeof(EcoKindFourRecord) == 0x44, "EcoKindFourRecord size");

} /* namespace engine::economyai */

#endif

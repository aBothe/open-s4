/*
 * EcoKindFourRecord.hpp - a sector record of EconomyAI.dll with kind 4 and subKind 2 (vtable 0x198161AC; constructor 0x198059D0,
 * deleting destructor 0x19805A20, destructor body 0x19805A40 which only steps down to the base vtable). The class name is a guess
 * from the kind the constructor stores at +0x10. The field +0x3C is a countdown in this class (the record's key3C), and the
 * constructor's two arguments are stored at +0x34 and +0x40 (EcoSectorRecord key34 and key40).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKINDFOURRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKINDFOURRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoKindFourRecord : public EcoSectorRecord {
public:
    /* 0x198161AC: the vtable of this class (the original table address; the class has no C++ virtual functions) */
    static constexpr uintptr_t kVtableAddress = 0x198161ACu;

    /* 0x198059D0 (thiscall, two arguments: firstValue (+0x34), secondValue (+0x40); ret 8; returns this): base constructor, then
     * the vtable 0x198161AC, kind 4, subKind 2, key2C, key38 and key3C 0, key30 1. */
    EcoKindFourRecord *Construct(int32_t firstValue, int32_t secondValue);

    /* 0x19805A20 (thiscall, one argument: flags; ret 4; returns this): the destructor body, then the block is freed with the DLL's
     * operator delete when bit 0 of flags is set. */
    EcoKindFourRecord *DeletingDestructor(uint8_t flags);

    /* 0x19805A50 (thiscall, no arguments; ret 0; returns al): decrements the countdown key3C. While it stays above 0 the answer is
     * false. Otherwise the countdown restarts at 5 and the answer is whether 0x19805DF0(key34) > 0x19805E20(key34). */
    bool TickCountdownAndCompare();

    /* 0x19805A90 (thiscall, no arguments; ret 0; returns al): vtable 0x198161AC slot 3 (the name is a guess) */
    bool AddNextRecord();

    /* 0x19805E20 (thiscall, one argument that is not read; ret 4; returns eax): sets key2C to the total for key34 */
    int32_t StoreKeyTotal(int32_t unusedArgument);

    /* 0x19805CD0 (thiscall, no arguments; ret 0; returns al): vtable 0x198161AC slot 5 (the name is a guess). Reads the kind 3
     * record of the owner (0x1980B8B0), then steps the state key30 (1 to 4) by value38 (1 or 2). The name of the state
     * machine is not known. The fallback when no step applies: value38 becomes 1 when the record of storedValue is missing. */
    bool AdvanceState();
};

static_assert(sizeof(EcoKindFourRecord) == sizeof(EcoSectorRecord), "EcoKindFourRecord adds no fields");

/* hook thunks of EcoKindFourRecord (original calling convention, ret N as the listing) */
EcoKindFourRecord *CC_THISCALL S4R_EcoKindFourRecord_Construct(EcoKindFourRecord *self, int32_t firstValue, int32_t secondValue);
EcoKindFourRecord *CC_THISCALL S4R_EcoKindFourRecord_DeletingDestructor(EcoKindFourRecord *self, uint8_t flags);
bool CC_THISCALL S4R_EcoKindFourRecord_TickCountdownAndCompare(EcoKindFourRecord *self);
bool CC_THISCALL S4R_EcoKindFourRecord_AdvanceState(EcoKindFourRecord *self);
bool CC_THISCALL S4R_EcoKindFourRecord_AddNextRecord(EcoKindFourRecord *self);
int32_t CC_THISCALL S4R_EcoKindFourRecord_StoreKeyTotal(EcoKindFourRecord *self, int32_t unusedArgument);

} /* namespace engine::economyai */

#endif

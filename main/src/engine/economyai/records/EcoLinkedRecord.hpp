/*
 * EcoLinkedRecord.hpp - a class of EconomyAI.dll with the vtable 0x198162DC, derived from the base class whose vtable is
 * 0x198160D0 (the base constructor 0x19802C90 sets that one). The class name is a guess. The fields of the constructor 0x19814050
 * (+0x0C to +0x34) are mapped; +0x04 and +0x08 (zeroed by the base constructor) and the rest of the object are not.
 */
#ifndef S4R_ECONOMYAI_ECOLINKEDRECORD_HPP
#define S4R_ECONOMYAI_ECOLINKEDRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoLinkedRecordSource.hpp"

namespace engine {
namespace economyai {

class EcoLinkedRecord {
public:
    /* 0x19814010 (thiscall, no arguments; ret 0; returns this): calls the base constructor 0x19802C90, then sets the
     * vtable to 0x198162DC. */
    EcoLinkedRecord *Construct();

    /* 0x198140B0 (thiscall, no arguments; ret 0): sets the vtable back to the base class table 0x198160D0. */
    void ResetToBaseVtable();

    /* 0x19814030 (thiscall, one argument: flags; ret 4; returns this): ResetToBaseVtable(); when bit 0 of flags is set,
     * frees this with operator delete of the DLL. */
    EcoLinkedRecord *DeletingDestructor(uint32_t flags);

    /* 0x19814050 (thiscall, five arguments; ret 0x14; returns this): calls the base constructor 0x19802C90, sets the vtable
     * to 0x198162DC and copies the words of the source (+0x00, +0x04, +0x08) and the table entry the third argument selects.
     * The fourth argument goes to +0x34, and to +0x2C when the copy of +0x08 is 0x2E. The fifth argument is stored as a double. */
    EcoLinkedRecord *ConstructFromSource(int32_t firstArgument, const EcoLinkedRecordSource *source, int32_t tableIndex,
                                         int32_t fourthArgument, int32_t fifthArgument);

    /* 0x198140C0 (interface slot 2 of this vtable, thiscall, no arguments; ret 0; returns st0): the double at +0x20 */
    double StoredDouble() const;

    /* data members (layout asserts below) */
    uint32_t vtable; /* +0x00: 0x198162DC while this class is constructed, 0x198160D0 after ResetToBaseVtable */
    uint8_t unmappedBeforeFirstArgument[0x08]; /* +0x04: zeroed by the base constructor (not named) */
    int32_t firstArgument;   /* +0x0C: first argument of ConstructFromSource */
    int32_t copiedWordAt08;  /* +0x10: copy of source->wordAt08 */
    int32_t copiedWordAt00;  /* +0x14: copy of source->wordAt00 */
    int32_t copiedWordAt04;  /* +0x18: copy of source->wordAt04 */
    uint8_t unmappedBeforeDouble[0x04]; /* +0x1C: not known */
    double doubleValue;      /* +0x20: the fifth argument as a double (read by StoredDouble) */
    int32_t tableWord;       /* +0x28: word of the selected table entry */
    int32_t conditionalWord; /* +0x2C: the fourth argument when copiedWordAt08 is 0x2E */
    uint8_t tableFlag;       /* +0x30: flag byte of the selected table entry */
    uint8_t unmappedAfterFlag[3]; /* +0x31: not known */
    int32_t fourthArgument;  /* +0x34: fourth argument of ConstructFromSource */
};

static_assert(offsetof(EcoLinkedRecord, vtable) == 0x00, "EcoLinkedRecord::vtable");
static_assert(offsetof(EcoLinkedRecord, firstArgument) == 0x0C, "EcoLinkedRecord::firstArgument");
static_assert(offsetof(EcoLinkedRecord, copiedWordAt08) == 0x10, "EcoLinkedRecord::copiedWordAt08");
static_assert(offsetof(EcoLinkedRecord, copiedWordAt00) == 0x14, "EcoLinkedRecord::copiedWordAt00");
static_assert(offsetof(EcoLinkedRecord, copiedWordAt04) == 0x18, "EcoLinkedRecord::copiedWordAt04");
static_assert(offsetof(EcoLinkedRecord, doubleValue) == 0x20, "EcoLinkedRecord::doubleValue");
static_assert(offsetof(EcoLinkedRecord, tableWord) == 0x28, "EcoLinkedRecord::tableWord");
static_assert(offsetof(EcoLinkedRecord, conditionalWord) == 0x2C, "EcoLinkedRecord::conditionalWord");
static_assert(offsetof(EcoLinkedRecord, tableFlag) == 0x30, "EcoLinkedRecord::tableFlag");
static_assert(offsetof(EcoLinkedRecord, fourthArgument) == 0x34, "EcoLinkedRecord::fourthArgument");

/* thunks: the original calling convention and ret N, defined in EcoLinkedRecord.cpp */
EcoLinkedRecord *CC_THISCALL S4R_EcoLinkedRecord_Construct(EcoLinkedRecord *self);
void CC_THISCALL S4R_EcoLinkedRecord_ResetToBaseVtable(EcoLinkedRecord *self);
EcoLinkedRecord *CC_THISCALL S4R_EcoLinkedRecord_DeletingDestructor(EcoLinkedRecord *self, uint32_t flags);
EcoLinkedRecord *CC_THISCALL S4R_EcoLinkedRecord_ConstructFromSource(EcoLinkedRecord *self, int32_t firstArgument,
                                                                     const EcoLinkedRecordSource *source, int32_t tableIndex,
                                                                     int32_t fourthArgument, int32_t fifthArgument);
double CC_THISCALL S4R_EcoLinkedRecord_StoredDouble(EcoLinkedRecord *self);

} /* namespace economyai */
} /* namespace engine */

#endif

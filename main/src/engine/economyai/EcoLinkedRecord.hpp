/*
 * EcoLinkedRecord.hpp - a class of EconomyAI.dll with the vtable 0x198162DC, derived from the base class whose vtable is
 * 0x198160D0 (the base constructor 0x19802C90 sets that one). The class name is a guess. Only the vptr is mapped; the
 * fields the base constructor zeroes (+0x04, +0x08) and the rest of the object are not part of this port.
 */
#ifndef S4R_ECONOMYAI_ECOLINKEDRECORD_HPP
#define S4R_ECONOMYAI_ECOLINKEDRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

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

    /* data member (layout assert below) */
    uint32_t vtable; /* +0x00: 0x198162DC while this class is constructed, 0x198160D0 after ResetToBaseVtable */
};

static_assert(offsetof(EcoLinkedRecord, vtable) == 0x00, "EcoLinkedRecord::vtable");

/* thunks: the original calling convention and ret N, defined in EcoLinkedRecord.cpp */
EcoLinkedRecord *CC_THISCALL S4R_EcoLinkedRecord_Construct(EcoLinkedRecord *self);
void CC_THISCALL S4R_EcoLinkedRecord_ResetToBaseVtable(EcoLinkedRecord *self);
EcoLinkedRecord *CC_THISCALL S4R_EcoLinkedRecord_DeletingDestructor(EcoLinkedRecord *self, uint32_t flags);

} /* namespace economyai */
} /* namespace engine */

#endif

/*
 * EcoKindEightRecord.hpp - a sector record of EconomyAI.dll with kind 8 and subKind 2 (vtable 0x19816194; constructor 0x19805220,
 * deleting destructor 0x19805250, destructor body 0x19805270 which only steps down to the base vtable). The class name is a guess
 * from the kind the constructor stores at +0x10. The record's other fields are EcoSectorRecord's. The method 0x19805280 (which
 * calls the list functions 0x19805590, 0x198055D0, 0x19805630 and 0x19805930) is not ported in this file.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKINDEIGHTRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKINDEIGHTRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoKindEightRecord : public EcoSectorRecord {
public:
    /* 0x19816194: the vtable of this class (the original table address; the class has no C++ virtual functions) */
    static constexpr uintptr_t kVtableAddress = 0x19816194u;

    /* 0x19805220 (thiscall, no arguments; ret 0; returns this): base constructor, then the vtable 0x19816194, kind 8, subKind 2,
     * storedValue 0, key2C 0, key40 0 and the byte at +0x3C set to 1 (the other bytes of the record are left alone). */
    EcoKindEightRecord *Construct();

    /* 0x19805250 (thiscall, one argument: flags; ret 4; returns this): the destructor body, then the block is freed with the
     * DLL's operator delete when bit 0 of flags is set. */
    EcoKindEightRecord *DeletingDestructor(uint8_t flags);
};

static_assert(sizeof(EcoKindEightRecord) == sizeof(EcoSectorRecord), "EcoKindEightRecord adds no fields");

/* hook thunks of EcoKindEightRecord (original calling convention, ret N as the listing) */
EcoKindEightRecord *CC_THISCALL S4R_EcoKindEightRecord_Construct(EcoKindEightRecord *self);
EcoKindEightRecord *CC_THISCALL S4R_EcoKindEightRecord_DeletingDestructor(EcoKindEightRecord *self, uint8_t flags);

} /* namespace engine::economyai */

#endif

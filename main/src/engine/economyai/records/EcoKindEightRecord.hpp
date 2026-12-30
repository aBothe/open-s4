/*
 * EcoKindEightRecord.hpp - a sector record of EconomyAI.dll with kind 8 and subKind 2 (vtable 0x19816194; constructor 0x19805220,
 * deleting destructor 0x19805250, destructor body 0x19805270 which only steps down to the base vtable). The class name is a guess
 * from the kind the constructor stores at +0x10. In this class key2C holds the shortage bits, key34 a state, key40 a countdown
 * and the low byte of +0x3C a flag. The names of the methods are guesses.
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

    /* 0x19805280 (thiscall, no arguments; ret 0; returns al): slot 2. Sets the shortage bits of key2C; true when a demand is
     * requested. */
    bool CheckShortage();
    /* 0x198053A0 (thiscall, no arguments; ret 0; returns al = 1): slot 3 */
    bool AddRequestedDemand();
    /* 0x19805480 (thiscall, no arguments; ret 0; returns al): slot 5 */
    bool AdvanceState();
    /* 0x19805630 (thiscall, no arguments; ret 0; returns al) */
    bool OrderFirstEligibleBuilding();
    /* 0x198057F0 (thiscall, no arguments; ret 0; returns al) */
    bool ClearReadyFlagForWeakBuildings();

    /* the byte at +0x3C (the low byte of key3C) */
    uint8_t &BuildingsReadyFlag() { return *reinterpret_cast<uint8_t *>(&key3C); }

    /* the bits of key2C */
    static constexpr int32_t kFirstShortage = 1;
    static constexpr int32_t kSecondShortage = 2;
    static constexpr int32_t kDemandRequested = 4;
};

static_assert(sizeof(EcoKindEightRecord) == sizeof(EcoSectorRecord), "EcoKindEightRecord adds no fields");

/* hook thunks of EcoKindEightRecord (original calling convention, ret N as the listing) */
EcoKindEightRecord *CC_THISCALL S4R_EcoKindEightRecord_Construct(EcoKindEightRecord *self);
EcoKindEightRecord *CC_THISCALL S4R_EcoKindEightRecord_DeletingDestructor(EcoKindEightRecord *self, uint8_t flags);
bool CC_THISCALL S4R_EcoKindEightRecord_CheckShortage(EcoKindEightRecord *self);
bool CC_THISCALL S4R_EcoKindEightRecord_AddRequestedDemand(EcoKindEightRecord *self);
bool CC_THISCALL S4R_EcoKindEightRecord_AdvanceState(EcoKindEightRecord *self);
bool CC_THISCALL S4R_EcoKindEightRecord_OrderFirstEligibleBuilding(EcoKindEightRecord *self);
bool CC_THISCALL S4R_EcoKindEightRecord_ClearReadyFlagForWeakBuildings(EcoKindEightRecord *self);

} /* namespace engine::economyai */

#endif

/*
 * EcoKindEightRecord.hpp - the record of kind 8 of EconomyAI.dll (vtable 0x19816194 of the original). The class name is a guess
 * from the kind, the method names are guesses. Slots 2 to 5 are in EcoKindEightRecord_Slots.cpp, the building walks in
 * EcoKindEightRecord_Buildings.cpp.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOKINDEIGHTRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOKINDEIGHTRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/sector/EcoSectorRecord.hpp"

namespace engine::economyai {

class EcoKindEightRecord final : public EcoSectorRecord {
public:
    /* 0x19805220 (thiscall, no arguments; ret 0; returns this): storedValue 0, shortage 0, countdown 0 and the flag 1 (state and
     * value38 are left alone) */
    EcoKindEightRecord();

    /* 0x19805280 (slot 2): sets the shortage bits; true when a demand is requested */
    bool Review() override;
    /* 0x198053A0 (slot 3, al = 1) */
    bool Execute() override;
    /* 0x19805470 (slot 4): true */
    bool IsReadyToStart() override;
    /* 0x19805480 (slot 5) */
    bool TryStart() override;

    /* 0x19805630 (thiscall, no arguments; ret 0; returns al) */
    bool OrderFirstEligibleBuilding();
    /* 0x198057F0 (thiscall, no arguments; ret 0; returns al) */
    bool ClearReadyFlagForWeakBuildings();
    /* 0x19805590 (stdcall, one argument; ret 4): ((value - 20) / 6) + 5, clamped to 5..15 */
    static int32_t ClampedCountFromValue(int32_t value);
    /* 0x198055D0 (thiscall, no arguments): the limit total of the kind 2 counts and two slot 36 values of the eco manager */
    int32_t EvaluateLimitTotal();
    /* 0x19805930 (thiscall, no arguments): passes a clamped count limit to the eco manager (slots 38, 80 and 78) */
    int32_t PushCountedLimitToEvaluator();

    /* the bits of shortage */
    static constexpr int32_t kFirstShortage = 1;
    static constexpr int32_t kSecondShortage = 2;
    static constexpr int32_t kDemandRequested = 4;

    int32_t shortage;           /* +0x2C */
    int32_t unmappedWordAt30;   /* +0x30: not written by the code of this class */
    int32_t state;              /* +0x34: not written by the constructor */
    int32_t value38;            /* +0x38: the storage's status code */
    uint8_t buildingsReadyFlag; /* +0x3C: 1 after construction */
    uint8_t unknownAt3D[3];
    int32_t countdown;          /* +0x40 */
};

static_assert(offsetof(EcoKindEightRecord, shortage) == 0x2C, "EcoKindEightRecord::shortage");
static_assert(offsetof(EcoKindEightRecord, state) == 0x34, "EcoKindEightRecord::state");
static_assert(offsetof(EcoKindEightRecord, value38) == 0x38, "EcoKindEightRecord::value38");
static_assert(offsetof(EcoKindEightRecord, buildingsReadyFlag) == 0x3C, "EcoKindEightRecord::buildingsReadyFlag");
static_assert(offsetof(EcoKindEightRecord, countdown) == 0x40, "EcoKindEightRecord::countdown");
static_assert(sizeof(EcoKindEightRecord) == 0x44, "EcoKindEightRecord size");

} /* namespace engine::economyai */

#endif

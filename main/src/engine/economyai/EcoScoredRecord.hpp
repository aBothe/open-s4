/*
 * EcoScoredRecord.hpp - a record with a rating and three further values (EconomyAI.dll, vtable 0x198161E8, image base
 * 0x19800000). Names are guesses: the rating is the first constructor argument, and the virtual slot 2 (0x19806D50) returns
 * 1000 - rating. Slot 0 (0x19807E20, the destructor) belongs to another part of the DLL and is not in this port.
 */
#ifndef S4R_ECONOMYAI_ECOSCOREDRECORD_HPP
#define S4R_ECONOMYAI_ECOSCOREDRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoScoredRecord {
public:
    /* 0x19806D20 (thiscall, four arguments, ret 0x10; returns this): base constructor, then the four values and the vtable */
    EcoScoredRecord *Construct(int32_t rating, int32_t argumentB, int32_t argumentC, int32_t argumentD);
    /* 0x19806D50 (thiscall, ret 0; the result is in st0): slot 2 of the vtable, 1000 - rating */
    double RemainingScore() const;

    /* the vtable of this class (slot 0 = 0x19807E20, slot 1 = 0x19802CB0, slot 2 = 0x19806D50) */
    static constexpr uint32_t kVtable = 0x198161E8u;

    /* data members (public so the layout asserts below can check them) */
    uint32_t vtable;      /* +0x00 */
    uint32_t baseWord4;   /* +0x04 base record field */
    int32_t baseCount8;   /* +0x08 base record count */
    int32_t rating;       /* +0x0C first argument */
    int32_t argumentB;    /* +0x10 second argument, stored as given */
    int32_t argumentC;    /* +0x14 third argument, stored as given */
    int32_t argumentD;    /* +0x18 fourth argument, stored as given */
};

static_assert(offsetof(EcoScoredRecord, vtable) == 0x00, "EcoScoredRecord::vtable");
static_assert(offsetof(EcoScoredRecord, baseWord4) == 0x04, "EcoScoredRecord::baseWord4");
static_assert(offsetof(EcoScoredRecord, baseCount8) == 0x08, "EcoScoredRecord::baseCount8");
static_assert(offsetof(EcoScoredRecord, rating) == 0x0C, "EcoScoredRecord::rating");
static_assert(offsetof(EcoScoredRecord, argumentB) == 0x10, "EcoScoredRecord::argumentB");
static_assert(offsetof(EcoScoredRecord, argumentC) == 0x14, "EcoScoredRecord::argumentC");
static_assert(offsetof(EcoScoredRecord, argumentD) == 0x18, "EcoScoredRecord::argumentD");
static_assert(sizeof(EcoScoredRecord) == 0x1C, "EcoScoredRecord size");

/* hook thunks: keep the calling convention and the ret N of each original entry */
EcoScoredRecord *CC_THISCALL S4R_EcoScoredRecord_Construct(EcoScoredRecord *self, int32_t rating, int32_t argumentB,
                                                           int32_t argumentC, int32_t argumentD);
double CC_THISCALL S4R_EcoScoredRecord_RemainingScore(EcoScoredRecord *self);

} /* namespace engine::economyai */

#endif

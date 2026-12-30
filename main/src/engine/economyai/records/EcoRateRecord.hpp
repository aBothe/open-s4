/*
 * EcoRateRecord.hpp - a list node of three values of EconomyAI.dll (vtable 0x19816214 of the original: deleting destructor,
 * IndexAsFloat, the third value as score). Class and field names are guesses.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECORATERECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECORATERECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"
#include "engine/economyai/records/EcoScoredNode.hpp"

namespace engine::economyai {

class EcoRateRecord final : public EcoScoredNode {
public:
    /* 0x19807860 (thiscall, three arguments; ret 0xC; returns this) */
    EcoRateRecord(int32_t firstValue, int32_t secondValue, int32_t thirdValue);

    /* 0x198078C0 (slot 2, returns st0): the third value (fild) */
    double Score() const override;

    int32_t firstValue;     /* +0x0C: first argument of the constructor */
    int32_t secondValue;    /* +0x10: second argument */
    int32_t thirdValue;     /* +0x14: third argument */
};

static_assert(offsetof(EcoRateRecord, firstValue) == 0x0C, "EcoRateRecord::firstValue");
static_assert(offsetof(EcoRateRecord, secondValue) == 0x10, "EcoRateRecord::secondValue");
static_assert(offsetof(EcoRateRecord, thirdValue) == 0x14, "EcoRateRecord::thirdValue");
static_assert(sizeof(EcoRateRecord) == 0x18, "EcoRateRecord size");

} /* namespace engine::economyai */

#endif

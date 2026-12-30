/*
 * EcoCounterRecord.hpp - the layout of a three-value record of EconomyAI.dll with vtable 0x1981620C. Class and field names
 * are guesses. The base part is the one of vtable 0x198160D0. Only the layout is used (the nodes of a path list); the DLL's
 * functions of the class are reached by nothing and are not rebuilt.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOCOUNTERRECORD_HPP
#define S4R_ENGINE_ECONOMYAI_ECOCOUNTERRECORD_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoCounterRecord {
public:
    void *vtableAddress;   /* +0x00: 0x1981620C */
    int32_t baseFirstWord; /* +0x04: base part */
    int32_t baseSecondWord; /* +0x08: base part */
    int32_t firstValue;    /* +0x0C: first value */
    int32_t secondValue;   /* +0x10: second value */
    int32_t thirdValue;    /* +0x14: third value */
};

static_assert(offsetof(EcoCounterRecord, vtableAddress) == 0x00, "EcoCounterRecord::vtableAddress");
static_assert(offsetof(EcoCounterRecord, firstValue) == 0x0C, "EcoCounterRecord::firstValue");
static_assert(offsetof(EcoCounterRecord, secondValue) == 0x10, "EcoCounterRecord::secondValue");
static_assert(offsetof(EcoCounterRecord, thirdValue) == 0x14, "EcoCounterRecord::thirdValue");

} /* namespace engine::economyai */

#endif

/*
 * EcoCellEntryVector.hpp - a vc6 std::vector of 16-byte entries as used by EconomyAI.dll's EcoSectorStorage (the output argument
 * of 0x1980CF90 and the local list of its scan). The entries are 16 bytes (the vector helpers 0x19810390 and 0x19810CD0 step by
 * 0x10); their +0x0C dword is a packed point (low 16 bits x, high 16 bits y) read by the callers. The class name is a guess.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOCELLENTRYVECTOR_HPP
#define S4R_ENGINE_ECONOMYAI_ECOCELLENTRYVECTOR_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoCellEntryVector {
public:
    uint8_t unknown00[0x04];      /* +0x00: not read by the ported code */
    uint8_t *begin;               /* +0x04 */
    uint8_t *end;                 /* +0x08 */
    uint8_t *capacityEnd;         /* +0x0C */
};

static_assert(offsetof(EcoCellEntryVector, begin) == 0x04, "EcoCellEntryVector::begin");
static_assert(offsetof(EcoCellEntryVector, end) == 0x08, "EcoCellEntryVector::end");
static_assert(offsetof(EcoCellEntryVector, capacityEnd) == 0x0C, "EcoCellEntryVector::capacityEnd");

} /* namespace engine::economyai */

#endif

/*
 * EcoPackedCellVector.hpp - a vc6 std::vector of dwords (packed cell keys) as used by EconomyAI.dll's EcoSectorStorage (the
 * argument of 0x1980CA80). Only begin (+4) and end (+8) are read by the ported code; the first dword and the capacity end
 * (+0x0C, a guess from the vc6 layout) are not used. The class name is a guess.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOPACKEDCELLVECTOR_HPP
#define S4R_ENGINE_ECONOMYAI_ECOPACKEDCELLVECTOR_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoPackedCellVector {
public:
    uint8_t unknown00[0x04];      /* +0x00: not read by the ported code */
    int32_t *begin;               /* +0x04 */
    int32_t *end;                 /* +0x08 */
    int32_t *capacityEnd;         /* +0x0C (a guess) */
};

static_assert(offsetof(EcoPackedCellVector, begin) == 0x04, "EcoPackedCellVector::begin");
static_assert(offsetof(EcoPackedCellVector, end) == 0x08, "EcoPackedCellVector::end");

} /* namespace engine::economyai */

#endif

/*
 * EcoWeightedMatches.hpp - a weighted count of the values of an int array of EconomyAI.dll (0x1980CBF0). The class name is a
 * guess: it has no object and no vtable; the weights (20 for kind 0x60, 5 for kind 0x70, 1 otherwise) and the meaning of the
 * kind codes are not known.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOWEIGHTEDMATCHES_HPP
#define S4R_ENGINE_ECONOMYAI_ECOWEIGHTEDMATCHES_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoWeightedMatches {
public:
    /* 0x1980CBF0 (stdcall, six arguments; ret 0x18; returns the sum in eax): the weight of kind is added for each element
     * of the array [begin, end) (4-byte elements, count = (end - begin) >> 2) that equals value. The third and the sixth
     * arguments are not read. The array is freed with operator delete at the end (delete of null when begin is null). */
    static uint32_t Sum(int32_t kind, int32_t value, uint32_t unusedThird, int32_t *begin, int32_t *end, uint32_t unusedSixth);
};

/* hook thunk of EcoWeightedMatches::Sum (0x1980CBF0) */
uint32_t CC_STDCALL S4R_EcoWeightedMatches_Sum(int32_t kind, int32_t value, uint32_t unusedThird, int32_t *begin, int32_t *end,
                                               uint32_t unusedSixth);

} /* namespace engine::economyai */

#endif

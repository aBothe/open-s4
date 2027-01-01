/**
 * @file WeightPolynomials.cpp
 * @brief WeightPolynomials (WeightPolynomials.hpp): the weighted quadratic sum at 0x50DE60.
 */
#include "game/astar/WeightRecord.hpp"
#include "msvc6.h"
#include "game/astar/WeightPolynomials.hpp"

namespace game::astar {

/* 0x50DE60 (thiscall, one stack argument: the record whose weights are at +0x10; ret 4): Sum. The original's
   counter of terms with w >= threshold is kept in a register and never returned, so it is not computed here. */
int32_t WeightPolynomials::Sum(const uint16_t *weights) const
{
    uint32_t total = 0;
    for (int k = 0; k < kTerms; ++k) {
        const uint32_t w = weights[k];
        const uint32_t value = static_cast<uint32_t>(terms[k].c) * w * w + static_cast<uint32_t>(terms[k].b) * w
                               + static_cast<uint32_t>(terms[k].a);
        total += value;
    }
    return static_cast<int32_t>(total);
}

} /* namespace game::astar */

int32_t CC_THISCALL S4R_WeightPolynomials_Sum(game::astar::WeightPolynomials *self, const void *record)
{
    const auto *weights = static_cast<const game::astar::WeightRecord *>(record)->weights;
    const int32_t result = self->Sum(weights);
    S4R_NO_TAIL_JUMP();
    return result;
}

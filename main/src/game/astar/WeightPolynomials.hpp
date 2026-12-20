/* game/astar/WeightPolynomials.hpp - WeightPolynomials (the name is a guess): eight quadratic terms, one per weight. Each term has four
   dwords: a at +0x00, b at +0x04, c at +0x08 and a threshold at +0x0C (the threshold is read by the original only for a count that the
   caller does not use). The weights are eight words given by the caller at its +0x10. Namespace game::astar. */
#ifndef S4R_WEIGHTPOLYNOMIALS_HPP
#define S4R_WEIGHTPOLYNOMIALS_HPP

#include "msvc6.h"

namespace game::astar {

class WeightPolynomials {
public:
    struct Term {
        int32_t a;          /* +0x00 */
        int32_t b;          /* +0x04 */
        int32_t c;          /* +0x08 */
        int32_t threshold;  /* +0x0C */
    };

    static constexpr int kTerms = 8;

    Term terms[kTerms];     /* +0x00 .. +0x7F */

    /* 0x50DE60 (thiscall, one stack argument: the caller's record; ret 4): Sum. For each term k, with w the word at weights[k]
       (the caller's +0x10 + 2k), adds c*w*w + b*w + a; returns the sum (32-bit, wrapping). */
    int32_t Sum(const uint16_t *weights) const;
};

}

static_assert(sizeof(game::astar::WeightPolynomials) == 0x80, "WeightPolynomials is eight four-dword terms");

int32_t CC_THISCALL S4R_WeightPolynomials_Sum(game::astar::WeightPolynomials *self, const void *record); /* 0x50DE60 (ret 4) */

#endif

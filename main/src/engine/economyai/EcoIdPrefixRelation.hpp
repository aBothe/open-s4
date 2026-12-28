/*
 * EcoIdPrefixRelation.hpp - a comparison of two ids of EconomyAI.dll (image base 0x19800000). The class has no state; the name
 * is a guess from 0x1980A4E0: the two numbers are related when they are equal or when the smaller one is the larger one with
 * decimal digits removed from its end (x / 10, x / 100, ... as signed division).
 *
 * Ported here: 0x1980A4E0 (stdcall, 2 arguments, ret 8; returns al).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOIDPREFIXRELATION_HPP
#define S4R_ENGINE_ECONOMYAI_ECOIDPREFIXRELATION_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoIdPrefixRelation {
public:
    /* 0x1980A4E0 (stdcall, 2 arguments, ret 8; returns al): true when the arguments are equal, or when repeated division of
     * the larger one by 10 (signed, truncating) reaches the smaller one before it reaches 0. */
    static bool IsEqualOrDecimalPrefix(int32_t first, int32_t second);
};

/* hook thunk: the original calling convention and ret size, defined in EcoIdPrefixRelation.cpp */
bool CC_STDCALL S4R_EcoIdPrefixRelation_IsEqualOrDecimalPrefix(int32_t first, int32_t second);

} /* namespace engine::economyai */

#endif

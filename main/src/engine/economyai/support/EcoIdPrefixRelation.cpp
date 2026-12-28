/*
 * EcoIdPrefixRelation.cpp - the id comparison of 0x1980A4E0 (see the header). The thunk keeps the stdcall convention and ret 8.
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoIdPrefixRelation.hpp"

namespace engine::economyai {

/* 0x1980A4E0 (stdcall, 2 arguments, ret 8; returns al):
 *   if first == second return 1
 *   let larger, smaller be the two values; t = larger / 10 (signed)
 *   while t != 0: if t == smaller return 1; t = t / 10 (signed)
 *   return 0
 * The original runs the same loop for both orders (first < second divides the second, first > second divides the first).
 * The division is the signed one the listing builds from 0x66666667 and sar 2 with the sign correction: truncation to zero. */
bool EcoIdPrefixRelation::IsEqualOrDecimalPrefix(int32_t first, int32_t second)
{
    if (first == second)
        return true;
    const int32_t larger = first < second ? second : first;
    const int32_t smaller = first < second ? first : second;
    for (int32_t shifted = larger / 10; shifted != 0; shifted /= 10) {
        if (shifted == smaller)
            return true;
    }
    return false;
}

/* 0x1980A4E0 thunk */
bool CC_STDCALL S4R_EcoIdPrefixRelation_IsEqualOrDecimalPrefix(int32_t first, int32_t second)
{
    const bool result = EcoIdPrefixRelation::IsEqualOrDecimalPrefix(first, second);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace engine::economyai */

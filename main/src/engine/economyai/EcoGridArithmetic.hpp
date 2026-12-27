/*
 * EcoGridArithmetic.hpp - two small arithmetic helpers of EconomyAI.dll (image base 0x19800000). No class owns them; they take
 * no `this`. The names are guesses from the listings: a 16.16 fixed-point position and a 10-wide row-major index.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOGRIDARITHMETIC_HPP
#define S4R_ENGINE_ECONOMYAI_ECOGRIDARITHMETIC_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

/* 0x1980A870 (stdcall, two arguments, ret 8; returns al). Guess: the blocks of two 16.16 positions are equal. */
bool EcoPositionsShareBlock(int32_t first, int32_t second);

/* 0x1980A4C0 (stdcall, two arguments, ret 8; returns eax). Guess: row-major index in a grid 10 cells wide. */
int32_t EcoIndexInTenWideRows(int32_t row, int32_t column);

/* hook thunks: the original calling convention and ret size */
bool CC_STDCALL S4R_EcoGridArithmetic_PositionsShareBlock(int32_t first, int32_t second);
int32_t CC_STDCALL S4R_EcoGridArithmetic_IndexInTenWideRows(int32_t row, int32_t column);

} /* namespace engine::economyai */

#endif

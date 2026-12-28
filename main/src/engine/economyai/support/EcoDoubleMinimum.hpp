/*
 * EcoDoubleMinimum.hpp - a double helper of EconomyAI.dll (0x198100F0). No class owns it; it takes no `this`. The name is a guess
 * from the listing: it returns the first argument unless the first is greater than the second, then the second.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECODOUBLEMINIMUM_HPP
#define S4R_ENGINE_ECONOMYAI_ECODOUBLEMINIMUM_HPP

#include "msvc6.h"

namespace engine::economyai {

/* 0x198100F0 (cdecl, two double arguments, ret 0; returns the result in st0). The body is the original x87 sequence itself (naked,
 * no prologue): the first argument is loaded, compared with the second and the second is returned only when the first is
 * greater (a NaN in either argument returns the first, as the status test of the listing does). */
double CC_CDECL S4R_EcoDoubleMinimum(double first, double second);

} /* namespace engine::economyai */

#endif

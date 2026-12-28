/*
 * EcoCodeSet.hpp - the predicate of EconomyAI.dll that tells whether a code is one of eight listed codes (0x1980E1D0, stdcall, one
 * argument; ret 4; bool in al). A free function: no object owns it. The name is neutral: the meaning of the codes is not known.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOCODESET_HPP
#define S4R_ENGINE_ECONOMYAI_ECOCODESET_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

/* 0x1980E1D0 (stdcall, one argument: the code; ret 4; bool in al). True for the codes 7, 9, 10, 11, 16, 20, 24 and 36 (the switch of
 * the listing: a byte table for codes 7 to 36 selects one of two jump targets); false for every other code. */
bool IsListedCode(int32_t code);

/* hook thunk (defined in EcoCodeSet.cpp) */
bool CC_STDCALL S4R_IsListedCode(int32_t code);

} /* namespace engine::economyai */

#endif

/*
 * EcoNoResult.hpp - a two-argument answer of EconomyAI.dll that is always 0. The class name is a guess: the object it belongs
 * to is not known; the name rests on the listing only (ret 8, no use of ecx, no reads).
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECONORESULT_HPP
#define S4R_ENGINE_ECONOMYAI_ECONORESULT_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoNoResult {
public:
    /* 0x1980EAB0 (stdcall, two arguments that are not read; ret 8; returns 0) */
    static uint32_t Answer(void *first, uint32_t second);
};

/* hook thunk of EcoNoResult::Answer (0x1980EAB0) */
uint32_t CC_STDCALL S4R_EcoNoResult_Answer(void *first, uint32_t second);

} /* namespace engine::economyai */

#endif

/*
 * EcoNoOperation.hpp - a two-argument call of EconomyAI.dll that does nothing (0x19805190: ret 8, no reads, no result). The class
 * name is a guess: the object or the caller it belongs to is not known.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECONOOPERATION_HPP
#define S4R_ENGINE_ECONOMYAI_ECONOOPERATION_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoNoOperation {
public:
    /* 0x19805190 (two stack arguments that are not read; ret 8; no result) */
    static void Ignore(void *first, int32_t second);
};

/* hook thunk of EcoNoOperation::Ignore (0x19805190) */
void CC_STDCALL S4R_EcoNoOperation_Ignore(void *first, int32_t second);

} /* namespace engine::economyai */

#endif

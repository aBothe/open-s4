/*
 * EcoNoOperation.cpp - the do-nothing call of EconomyAI.dll (see EcoNoOperation.hpp).
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoNoOperation.hpp"

namespace engine::economyai {

/* 0x19805190 (ret 8): ret 8 */
void EcoNoOperation::Ignore(void *first, int32_t second)
{
    (void)first;
    (void)second;
}

/* hook thunk: 0x19805190 (ret 8) */
void CC_STDCALL S4R_EcoNoOperation_Ignore(void *first, int32_t second)
{
    EcoNoOperation::Ignore(first, second);
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */

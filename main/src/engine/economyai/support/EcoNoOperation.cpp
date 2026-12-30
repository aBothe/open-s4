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

} /* namespace engine::economyai */

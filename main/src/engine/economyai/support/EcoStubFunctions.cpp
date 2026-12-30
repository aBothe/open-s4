/*
 * EcoStubFunctions.cpp - the leaf functions of EconomyAI.dll declared in EcoStubFunctions.hpp. Each body is the listing's
 * body; the thunks keep the original calling convention and ret size.
 */
#include "msvc6.h"
#include "engine/economyai/support/EconomyMemory.hpp"
#include "engine/economyai/support/EcoStubFunctions.hpp"

namespace engine::economyai {

/* 0x19813CB0 thunk: ret 8, empty body */
void CC_STDCALL S4R_EcoNoOpStdcallTwo_19813CB0(uint32_t firstArgument, uint32_t secondArgument)
{
    (void)firstArgument;
    (void)secondArgument;
    S4R_NO_TAIL_JUMP();
}

/* 0x19813CC0 thunk: xor eax, eax; ret */
int32_t CC_CDECL S4R_EcoReturnZero_19813CC0(void)
{
    S4R_NO_TAIL_JUMP();
    return 0;
}

/* 0x19813CD0 thunk: ret 4, empty body */
void CC_STDCALL S4R_EcoNoOpStdcallOne_19813CD0(uint32_t argument)
{
    (void)argument;
    S4R_NO_TAIL_JUMP();
}

/* 0x19813CF0 thunk: ret 8, empty body */
void CC_STDCALL S4R_EcoNoOpStdcallTwo_19813CF0(uint32_t firstArgument, uint32_t secondArgument)
{
    (void)firstArgument;
    (void)secondArgument;
    S4R_NO_TAIL_JUMP();
}

} /* namespace engine::economyai */

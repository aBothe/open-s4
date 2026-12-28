/*
 * EcoStubFunctions.hpp - small leaf functions of EconomyAI.dll that do nothing, return a constant, or free one block. They
 * are not members of a mapped class, so they are free functions. Each thunk keeps the original calling convention and ret
 * size. 0x19813CB0, 0x19813CC0, 0x19813CD0 and 0x19813CF0 are slots 4, 5, 6 and 8 of the 11-slot vtable 0x19816298 of
 * EcoDecisionPlanner (slot 7, 0x19813D00, is not in this file); the other entries have no mapped owner.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSTUBFUNCTIONS_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSTUBFUNCTIONS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

/* 0x19813CB0 (stdcall, two arguments; ret 8): does nothing (EcoDecisionPlanner vtable slot 4) */
void CC_STDCALL S4R_EcoNoOpStdcallTwo_19813CB0(uint32_t firstArgument, uint32_t secondArgument);

/* 0x19813CC0 (no stack arguments; ret 0): returns 0 in eax (EcoDecisionPlanner vtable slot 5) */
int32_t CC_CDECL S4R_EcoReturnZero_19813CC0(void);

/* 0x19813CD0 (stdcall, one argument; ret 4): does nothing (EcoDecisionPlanner vtable slot 6) */
void CC_STDCALL S4R_EcoNoOpStdcallOne_19813CD0(uint32_t argument);

/* 0x19813CF0 (stdcall, two arguments; ret 8): does nothing (EcoDecisionPlanner vtable slot 8) */
void CC_STDCALL S4R_EcoNoOpStdcallTwo_19813CF0(uint32_t firstArgument, uint32_t secondArgument);

/* 0x19814120 (no stack arguments; ret 0): returns 2 in eax */
int32_t CC_CDECL S4R_EcoReturnTwo_19814120(void);

/* 0x198142A0 (stdcall, two arguments; ret 8): does nothing */
void CC_STDCALL S4R_EcoNoOpStdcallTwo_198142A0(uint32_t firstArgument, uint32_t secondArgument);

/* 0x198142C0 (stdcall, one argument; ret 4): does nothing (its padding follows; the body at 0x198142D0 is another function) */
void CC_STDCALL S4R_EcoNoOpStdcallOne_198142C0(uint32_t argument);

/* 0x198142B0 (stdcall, two arguments; ret 8): frees the first argument with operator delete of the DLL; the second is unused */
void CC_STDCALL S4R_EcoDeleteFirstStdcallTwo_198142B0(void *block, uint32_t unusedSecondArgument);

} /* namespace engine::economyai */

#endif

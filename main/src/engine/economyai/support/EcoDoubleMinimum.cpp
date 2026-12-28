/*
 * EcoDoubleMinimum.cpp - the double helper of EcoDoubleMinimum.hpp. The function is naked: its body is the listing of 0x198100F0,
 * kept as x87 instructions because the value feeds a decision. Argument offsets: first at 4(%esp), second at 12(%esp).
 */
#include "msvc6.h"
#include "engine/economyai/support/EcoDoubleMinimum.hpp"

namespace engine::economyai {

/* 0x198100F0 (cdecl, two double arguments, ret 0; returns st0):
 *   fld first; fcomp second; fnstsw ax; test ah, 0x41; jne return_first; fld second; ret; return_first: fld first; ret */
__attribute__((naked)) double CC_CDECL S4R_EcoDoubleMinimum(double first, double second)
{
    __asm__ __volatile__(
        "fldl 4(%esp)\n\t"
        "fcompl 12(%esp)\n\t"
        "fnstsw %ax\n\t"
        "testb $0x41, %ah\n\t"
        "jne 1f\n\t"
        "fldl 12(%esp)\n\t"
        "ret\n"
        "1:\n\t"
        "fldl 4(%esp)\n\t"
        "ret\n\t");
}

} /* namespace engine::economyai */

/* crt/Power.cpp - the two powers the program takes (n^2 and n^3 of integers), with MSVCRT.DLL's rounding.
 *
 * msvcrt's _CIpow computes with the x87 transcendentals in the caller's precision (rounding to nearest), so under the
 * 24-bit precision Direct3D sets, 70000^3 is 343000014127104 and (-69998)^3 is -342970620444672. The UCRT's _CIpow returns
 * the exact double. This is msvcrt's x87 path for a finite base and a positive integer exponent. */
#include "crt/Msvcrt.hpp"

__asm__(".text\n"
        ".globl _S4R_CIpowInteger\n"
        "_S4R_CIpowInteger:\n" /* st(0) = exponent, st(1) = base */
        "  subl  $8, %esp\n"
        "  fnstcw (%esp)\n"
        "  movw  (%esp), %ax\n"
        "  andw  $0x0300, %ax\n" /* the caller's precision, all exceptions masked, rounding to nearest */
        "  orw   $0x007F, %ax\n"
        "  movw  %ax, 2(%esp)\n"
        "  fldcw 2(%esp)\n"
        "  fistl 4(%esp)\n"
        "  movl  4(%esp), %ecx\n"
        "  andl  $1, %ecx\n" /* an odd exponent keeps the sign */
        "  fxch  %st(1)\n"
        "  ftst\n"
        "  fnstsw %ax\n"
        "  testb $0x40, %ah\n" /* a zero base is the result */
        "  jnz   3f\n"
        "  testb $0x01, %ah\n"
        "  jz    1f\n"
        "  fchs\n"
        "  jmp   2f\n"
        "1:\n"
        "  xorl  %ecx, %ecx\n"
        "2:\n"
        "  fyl2x\n"
        "  fld   %st(0)\n"
        "  frndint\n"
        "  .byte 0xDC, 0xE1\n" /* fsubr st(1), st(0) */
        "  fxch  %st(1)\n"
        "  fchs\n"
        "  f2xm1\n"
        "  fld1\n"
        "  .byte 0xDE, 0xC1\n" /* faddp st(1), st(0) */
        "  fscale\n"
        "  fstp  %st(1)\n"
        "  testl %ecx, %ecx\n"
        "  jz    4f\n"
        "  fchs\n"
        "  jmp   4f\n"
        "3:\n"
        "  fstp  %st(1)\n"
        "4:\n"
        "  fldcw (%esp)\n"
        "  addl  $8, %esp\n"
        "  ret\n");

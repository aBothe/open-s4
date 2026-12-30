/* crt/Ftol.cpp - S4R_Ftol, the _ftol of msvcrt.dll, instruction for instruction:
 *   fnstcw [ebp-2]; ax = [ebp-2] | 0x0C00 (truncate); fldcw ax; fistp qword [ebp-0Ch]; fldcw [ebp-2]; edx:eax = result */
#include "crt/Msvcrt.hpp"

__asm__(".text\n"
        ".globl _S4R_Ftol\n"
        "_S4R_Ftol:\n"
        "  pushl %ebp\n"
        "  movl  %esp, %ebp\n"
        "  subl  $12, %esp\n"
        "  wait\n"
        "  fnstcw -2(%ebp)\n"
        "  wait\n"
        "  movw  -2(%ebp), %ax\n"
        "  orb   $0x0C, %ah\n"
        "  movw  %ax, -4(%ebp)\n"
        "  fldcw -4(%ebp)\n"
        "  fistpll -12(%ebp)\n"
        "  fldcw -2(%ebp)\n"
        "  movl  -12(%ebp), %eax\n"
        "  movl  -8(%ebp), %edx\n"
        "  leave\n"
        "  ret\n");

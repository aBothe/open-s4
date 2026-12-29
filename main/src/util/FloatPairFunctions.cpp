/* util/FloatPairFunctions.cpp - the two naked float helpers of FloatPairFunctions.hpp. Each body is the listing as GNU inline asm
 * (Intel syntax); the comment after an instruction is its address in S4_Main.exe. The stack offsets are those at entry: no
 * push comes before the first use of an argument.
 */
#include "util/FloatPairFunctions.hpp"

/* 0.0f (0x5C5168 of the original), read by the inline asm below */
extern "C" __attribute__((used)) const uint32_t S4R_kFloatPairZero = 0x00000000u;

/* 0x51BB20 (cdecl, two stack arguments; plain ret; returns eax). */
__attribute__((naked)) int32_t S4R_FloatPairSignCode(float, float)
{
    __asm__(
        ".intel_syntax noprefix\n\t"
        "fld dword ptr [esp + 4]\n\t"            /* 0051bb20 */
        "fsub dword ptr [esp + 8]\n\t"           /* 0051bb24 */
        "fld dword ptr [esp + 4]\n\t"            /* 0051bb28 */
        "fadd dword ptr [esp + 8]\n\t"           /* 0051bb2c */
        "fst dword ptr [esp + 4]\n\t"            /* 0051bb30 */
        "fcomp dword ptr [_S4R_kFloatPairZero]\n\t"         /* 0051bb34 */
        "fnstsw ax\n\t"                          /* 0051bb3a */
        "test ah, 1\n\t"                         /* 0051bb3c */
        "je .L_51bb48\n\t"                       /* 0051bb3f */
        "mov edx, 1\n\t"                         /* 0051bb41 */
        "jmp .L_51bb4a\n\t"                      /* 0051bb46 */
        ".L_51bb48:\n\t"
        "xor edx, edx\n\t"                       /* 0051bb48 */
        ".L_51bb4a:\n\t"
        "fld dword ptr [esp + 4]\n\t"            /* 0051bb4a */
        "fcomp dword ptr [_S4R_kFloatPairZero]\n\t"         /* 0051bb4e */
        "fnstsw ax\n\t"                          /* 0051bb54 */
        "test ah, 0x40\n\t"                      /* 0051bb56 */
        "je .L_51bb62\n\t"                       /* 0051bb59 */
        "mov ecx, 1\n\t"                         /* 0051bb5b */
        "jmp .L_51bb64\n\t"                      /* 0051bb60 */
        ".L_51bb62:\n\t"
        "xor ecx, ecx\n\t"                       /* 0051bb62 */
        ".L_51bb64:\n\t"
        "fcom dword ptr [_S4R_kFloatPairZero]\n\t"          /* 0051bb64 */
        "fnstsw ax\n\t"                          /* 0051bb6a */
        "test ah, 1\n\t"                         /* 0051bb6c */
        "je .L_51bb78\n\t"                       /* 0051bb6f */
        "mov eax, 1\n\t"                         /* 0051bb71 */
        "jmp .L_51bb7a\n\t"                      /* 0051bb76 */
        ".L_51bb78:\n\t"
        "xor eax, eax\n\t"                       /* 0051bb78 */
        ".L_51bb7a:\n\t"
        "and eax, ecx\n\t"                       /* 0051bb7a */
        "or eax, edx\n\t"                        /* 0051bb7c */
        "mov ecx, eax\n\t"                       /* 0051bb7e */
        "je .L_51bb8e\n\t"                       /* 0051bb80 */
        "fchs\n\t"                               /* 0051bb82 */
        "fld dword ptr [esp + 4]\n\t"            /* 0051bb84 */
        "fchs\n\t"                               /* 0051bb88 */
        "fstp dword ptr [esp + 4]\n\t"           /* 0051bb8a */
        ".L_51bb8e:\n\t"
        "fadd st(0), st(0)\n\t"                  /* 0051bb8e */
        "fcom dword ptr [esp + 4]\n\t"           /* 0051bb90 */
        "fnstsw ax\n\t"                          /* 0051bb94 */
        "test ah, 0x41\n\t"                      /* 0051bb96 */
        "je .L_51bba2\n\t"                       /* 0051bb99 */
        "mov edx, 1\n\t"                         /* 0051bb9b */
        "jmp .L_51bba4\n\t"                      /* 0051bba0 */
        ".L_51bba2:\n\t"
        "xor edx, edx\n\t"                       /* 0051bba2 */
        ".L_51bba4:\n\t"
        "fld dword ptr [esp + 4]\n\t"            /* 0051bba4 */
        "fchs\n\t"                               /* 0051bba8 */
        "fxch st(1)\n\t"                         /* 0051bbaa */
        "fcompp\n\t"                             /* 0051bbac */
        "fnstsw ax\n\t"                          /* 0051bbae */
        "test ah, 0x41\n\t"                      /* 0051bbb0 */
        "je .L_51bbc6\n\t"                       /* 0051bbb3 */
        "mov eax, 1\n\t"                         /* 0051bbb5 */
        "push esi\n\t"                           /* 0051bbba */
        "lea esi, [eax + ecx*2]\n\t"             /* 0051bbbb */
        "mov eax, ecx\n\t"                       /* 0051bbbe */
        "add eax, esi\n\t"                       /* 0051bbc0 */
        "pop esi\n\t"                            /* 0051bbc2 */
        "add eax, edx\n\t"                       /* 0051bbc3 */
        "ret\n\t"                                /* 0051bbc5 */
        ".L_51bbc6:\n\t"
        "xor eax, eax\n\t"                       /* 0051bbc6 */
        "push esi\n\t"                           /* 0051bbc8 */
        "lea esi, [eax + ecx*2]\n\t"             /* 0051bbc9 */
        "mov eax, ecx\n\t"                       /* 0051bbcc */
        "add eax, esi\n\t"                       /* 0051bbce */
        "pop esi\n\t"                            /* 0051bbd0 */
        "add eax, edx\n\t"                       /* 0051bbd1 */
        "ret\n\t"                                /* 0051bbd3 */
        ".att_syntax prefix\n\t"
    );
}

/* 0x51BCD0 (cdecl, two stack arguments; plain ret; returns st0): the float twin of game::map::HexDistance (0x51BCA0). */
__attribute__((naked)) float S4R_HexDistanceFloat(float, float)
{
    __asm__(
        ".intel_syntax noprefix\n\t"
        "push ecx\n\t"                           /* 0051bcd0 */
        "fld dword ptr [esp + 8]\n\t"            /* 0051bcd1 */
        "push esi\n\t"                           /* 0051bcd5 */
        "mov eax, dword ptr [__imp__s4r_crt_ftol]\n\t"                  /* 0051bcd6 (call of the stub 0x5b043e = _ftol; the stub is loaded into eax first, as the
                                                    direct absolute call crashes the assembler here; _ftol reads st0 only) */
        "call eax\n\t"                           /* 0051bcd6 (_ftol: the truncated first argument, in eax) */
        "fld dword ptr [esp + 0x10]\n\t"         /* 0051bcdb */
        "mov esi, eax\n\t"                       /* 0051bcdf */
        "mov eax, dword ptr [__imp__s4r_crt_ftol]\n\t"                  /* 0051bce1 (the stub 0x5b043e = _ftol, as above) */
        "call eax\n\t"                           /* 0051bce1 (_ftol: the truncated second argument, in eax) */
        "fld dword ptr [esp + 0xc]\n\t"          /* 0051bce6 */
        "fabs\n\t"                               /* 0051bcea */
        "fld dword ptr [esp + 0x10]\n\t"         /* 0051bcec */
        "xor esi, eax\n\t"                       /* 0051bcf0 (sets the sign flag for jl below) */
        "fabs\n\t"                               /* 0051bcf2 */
        "fstp dword ptr [esp + 0x10]\n\t"        /* 0051bcf4 */
        "mov dword ptr [esp + 4], esi\n\t"       /* 0051bcf8 */
        "pop esi\n\t"                            /* 0051bcfc */
        "jl .L_51bd12\n\t"                       /* 0051bcfd */
        "fcom dword ptr [esp + 0xc]\n\t"         /* 0051bcff */
        "fnstsw ax\n\t"                          /* 0051bd03 */
        "test ah, 1\n\t"                         /* 0051bd05 */
        "je .L_51bd16\n\t"                       /* 0051bd08 */
        "fstp st(0)\n\t"                         /* 0051bd0a */
        "fld dword ptr [esp + 0xc]\n\t"          /* 0051bd0c */
        "pop ecx\n\t"                            /* 0051bd10 */
        "ret\n\t"                                /* 0051bd11 */
        ".L_51bd12:\n\t"
        "fadd dword ptr [esp + 0xc]\n\t"         /* 0051bd12 */
        ".L_51bd16:\n\t"
        "pop ecx\n\t"                            /* 0051bd16 */
        "ret\n\t"                                /* 0051bd17 */
        ".att_syntax prefix\n\t"
    );
}

/* util/FloatPairFunctions.cpp - the two float helpers of FloatPairFunctions.hpp. Both round toward zero to single precision,
 * as the original's x87 code under the game's control word. The listing above each is that of S4_Main.exe.
 */
#include "util/FloatPairFunctions.hpp"
#include "util/Ftol.hpp"

/* 0x51BB20 (cdecl, two stack arguments; plain ret; returns eax).
 *   0051bb20  fld dword ptr [esp + 4]
 *   0051bb24  fsub dword ptr [esp + 8]
 *   0051bb28  fld dword ptr [esp + 4]
 *   0051bb2c  fadd dword ptr [esp + 8]
 *   0051bb30  fst dword ptr [esp + 4]
 *   0051bb34  fcomp dword ptr [0.0f]
 *   0051bb3a  fnstsw ax
 *   0051bb3c  test ah, 1
 *   0051bb3f  je .L_51bb48
 *   0051bb41  mov edx, 1
 *   0051bb46  jmp .L_51bb4a
 *   .L_51bb48:
 *   0051bb48  xor edx, edx
 *   .L_51bb4a:
 *   0051bb4a  fld dword ptr [esp + 4]
 *   0051bb4e  fcomp dword ptr [0.0f]
 *   0051bb54  fnstsw ax
 *   0051bb56  test ah, 0x40
 *   0051bb59  je .L_51bb62
 *   0051bb5b  mov ecx, 1
 *   0051bb60  jmp .L_51bb64
 *   .L_51bb62:
 *   0051bb62  xor ecx, ecx
 *   .L_51bb64:
 *   0051bb64  fcom dword ptr [0.0f]
 *   0051bb6a  fnstsw ax
 *   0051bb6c  test ah, 1
 *   0051bb6f  je .L_51bb78
 *   0051bb71  mov eax, 1
 *   0051bb76  jmp .L_51bb7a
 *   .L_51bb78:
 *   0051bb78  xor eax, eax
 *   .L_51bb7a:
 *   0051bb7a  and eax, ecx
 *   0051bb7c  or eax, edx
 *   0051bb7e  mov ecx, eax
 *   0051bb80  je .L_51bb8e
 *   0051bb82  fchs
 *   0051bb84  fld dword ptr [esp + 4]
 *   0051bb88  fchs
 *   0051bb8a  fstp dword ptr [esp + 4]
 *   .L_51bb8e:
 *   0051bb8e  fadd st(0), st(0)
 *   0051bb90  fcom dword ptr [esp + 4]
 *   0051bb94  fnstsw ax
 *   0051bb96  test ah, 0x41
 *   0051bb99  je .L_51bba2
 *   0051bb9b  mov edx, 1
 *   0051bba0  jmp .L_51bba4
 *   .L_51bba2:
 *   0051bba2  xor edx, edx
 *   .L_51bba4:
 *   0051bba4  fld dword ptr [esp + 4]
 *   0051bba8  fchs
 *   0051bbaa  fxch st(1)
 *   0051bbac  fcompp
 *   0051bbae  fnstsw ax
 *   0051bbb0  test ah, 0x41
 *   0051bbb3  je .L_51bbc6
 *   0051bbb5  mov eax, 1
 *   0051bbba  push esi
 *   0051bbbb  lea esi, [eax + ecx*2]
 *   0051bbbe  mov eax, ecx
 *   0051bbc0  add eax, esi
 *   0051bbc2  pop esi
 *   0051bbc3  add eax, edx
 *   0051bbc5  ret
 *   .L_51bbc6:
 *   0051bbc6  xor eax, eax
 *   0051bbc8  push esi
 *   0051bbc9  lea esi, [eax + ecx*2]
 *   0051bbcc  mov eax, ecx
 *   0051bbce  add eax, esi
 *   0051bbd0  pop esi
 *   0051bbd1  add eax, edx
 *   0051bbd3  ret */
int32_t S4R_FloatPairSignCode(float a, float b)
{
    float sum = a + b;
    float difference = a - b;
    const int32_t sumNegative = !(sum >= 0.0f);
    const int32_t sumZero = !(sum < 0.0f || sum > 0.0f);
    const int32_t differenceNegative = !(difference >= 0.0f);
    const int32_t mirrored = (differenceNegative & sumZero) | sumNegative;
    if (mirrored) {
        difference = -difference;
        sum = -sum;
    }
    const double doubled = static_cast<double>(difference) + difference;
    const int32_t notAboveSum = !(doubled > sum);
    const int32_t notAboveNegatedSum = !(doubled > -static_cast<double>(sum));
    return notAboveNegatedSum + 3 * mirrored + notAboveSum;
}

/* 0x51BCD0 (cdecl, two stack arguments; plain ret; returns st0): the float twin of game::map::HexDistance (0x51BCA0).
 *   0051bcd0  push ecx
 *   0051bcd1  fld dword ptr [esp + 8]
 *   0051bcd5  push esi
 *   mov eax, offset _ftol
 *   0051bcd6  call eax
 *   0051bcdb  fld dword ptr [esp + 0x10]
 *   0051bcdf  mov esi, eax
 *   0051bce1  mov eax, offset _ftol
 *   0051bce1  call eax
 *   0051bce6  fld dword ptr [esp + 0xc]
 *   0051bcea  fabs
 *   0051bcec  fld dword ptr [esp + 0x10]
 *   0051bcf0  xor esi, eax
 *   0051bcf2  fabs
 *   0051bcf4  fstp dword ptr [esp + 0x10]
 *   0051bcf8  mov dword ptr [esp + 4], esi
 *   0051bcfc  pop esi
 *   0051bcfd  jl .L_51bd12
 *   0051bcff  fcom dword ptr [esp + 0xc]
 *   0051bd03  fnstsw ax
 *   0051bd05  test ah, 1
 *   0051bd08  je .L_51bd16
 *   0051bd0a  fstp st(0)
 *   0051bd0c  fld dword ptr [esp + 0xc]
 *   0051bd10  pop ecx
 *   0051bd11  ret
 *   .L_51bd12:
 *   0051bd12  fadd dword ptr [esp + 0xc]
 *   .L_51bd16:
 *   0051bd16  pop ecx
 *   0051bd17  ret */
float S4R_HexDistanceFloat(float dx, float dy)
{
    const int32_t wholeX = util::TruncateToInt(dx), wholeY = util::TruncateToInt(dy);
    const float absoluteX = __builtin_fabsf(dx), absoluteY = __builtin_fabsf(dy);
    if ((wholeX ^ wholeY) < 0)
        return absoluteX + absoluteY;
    return !(absoluteX >= absoluteY) ? absoluteY : absoluteX;
}

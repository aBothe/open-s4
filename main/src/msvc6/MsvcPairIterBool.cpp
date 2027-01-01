/**
 * @file MsvcPairIterBool.cpp
 * @brief msvc6::MsvcPairIterBool (guess: the std::pair<iterator, bool> built after a map insert)
 * @details
 *   `src/msvc6/MsvcPairIterBool.cpp` (with `MsvcPairIterBool.hpp`)
 *   the pair constructor 0x4966A0 (thiscall, two stack arguments, ret 8): `first` = the dword at the first argument, `second` =
 *   the byte at the second, and the result is `this` (mov eax, ecx). Its caller is the text parser at 0x4914CC and 37 more sites
 *   (38 in all), each after the map insert 0x496450 (not rebuilt). Hooked.
 */

/*
 * Original code (0x4966A0):
 *   mov eax, ecx            ; this
 *   mov ecx, [esp+4]        ; first argument
 *   mov edx, [ecx]
 *   mov ecx, [esp+8]        ; second argument
 *   mov [eax], edx          ; first  = *first
 *   mov dl, [ecx]
 *   mov [eax+4], dl         ; second = *second
 *   ret 8
 */
#include "msvc6/MsvcPairIterBool.hpp"
#include "msvc6.h"

namespace msvc6 {

MsvcPairIterBool *MsvcPairIterBool::Init(const uint32_t *firstArg, const uint8_t *secondArg)
{
    first = *firstArg;
    second = *secondArg;
    return this;
}

MsvcPairIterBool *CC_THISCALL S4R_MsvcPairIterBool_Init(MsvcPairIterBool *self, const uint32_t *firstArg, const uint8_t *secondArg)
{
    MsvcPairIterBool *const result = self->Init(firstArg, secondArg);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace msvc6 */

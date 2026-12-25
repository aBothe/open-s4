/**
 * @file ScriptRandomRoll.cpp
 * @brief the Lua command 0x484500 of S4_Main.exe (namespace game::script; declared in ScriptNumberCommands.hpp)
 * @details
 *   One number argument x. When 1.0 <= x <= 10000.0 one draw of the shared game random is taken and the result is
 *   _ftol(r * (1/65536) * x), where r is the high word of the new seed; otherwise the result is 0. The product is computed
 *   in x87 extended precision in the original's order (fild r, fmul by the float 1/65536, fmul by x), so the inline asm
 *   below keeps that, and the truncation is the CRT's _ftol (0x5B043E) as in the original. A NaN fails both tests, as in the
 *   original. The result is pushed with lua_pushnumber; the eax after the push is returned, as in ScriptNumberCommands.cpp.
 *
 *   The shared random is the state object whose pointer is at 0xA32A04 (game::CGameClock::Current): its count is the dword at
 *   +0x50 (incremented first) and its seed the dword at +0x4C (seed = seed * 0x6C078965 + 1). See CDarkTribe.hpp.
 *
 *   Constants of the original: 1.0 at 0x5D6540 (double), 10000.0 at 0x5D6538 (double), 1/65536 at 0x5D6534 (float).
 *
 *   Listing of the original (0x484500 to its ret at 0x4845B2; the nops after it are padding):
 *   484500  sub esp, 8
 *   484503  mov eax, [0x7792A0]              ; OfGameRun()
 *   484508  push esi
 *   484509  push 1
 *   48450B  mov [esp+8], 0                   ; local A+0 = result = 0
 *   484513  mov esi, [eax+0xC]               ; the Lua holder
 *   484516  mov ecx, [esi]
 *   484518  mov [0xA340E4], ecx              ; holder->Select()
 *   48451E  mov ecx, esi
 *   484520  call 0x47F840                    ; S4R_LuaCheckArg(holder, 1)
 *   484525  push 1
 *   484527  call 0x5A35A0                    ; GetParam(1)
 *   48452C  push eax
 *   48452D  call 0x5A3A50                    ; ToNumber(index): x in st(0)
 *   484532  fcom qword [0x5D6540]            ; 1.0
 *   484538  add esp, 8
 *   48453B  fnstsw ax
 *   48453D  test ah, 1                       ; C0: x < 1.0 or unordered
 *   484540  jne 0x484592
 *   484542  fcom qword [0x5D6538]            ; 10000.0
 *   484548  fnstsw ax
 *   48454A  test ah, 0x41                    ; C0 or C3: x <= 10000.0 (C3 set when equal)
 *   48454D  je 0x484592                      ; x > 10000.0 (or unordered): result 0
 *   48454F  mov edx, [0xA32A04]              ; the shared game random's object
 *   484555  mov [esp+8], 0                   ; ... local A+4 = 0: the high dword of the fild
 *   48455D  mov ecx, [edx+0x50]
 *   484560  lea eax, [edx+0x4C]
 *   484563  inc ecx
 *   484564  mov [eax+4], ecx                 ; count++
 *   484567  mov ecx, [eax]
 *   484569  imul ecx, ecx, 0x6C078965
 *   48456F  inc ecx
 *   484570  mov [eax], ecx                   ; seed = seed * 0x6C078965 + 1
 *   484572  shr ecx, 0x10
 *   484575  mov [esp+4], ecx                 ; local A+0 = r (the high word of the seed)
 *   484579  fild qword [esp+4]               ; r (the high dword of the qword is the 0 at A+4)
 *   48457D  fmul dword [0x5D6534]            ; r * (1/65536)
 *   484583  fmul st(1)                       ; * x
 *   484585  call 0x5B043E                    ; _ftol
 *   48458A  fstp st(0)                       ; pops x
 *   48458C  mov [esp+4], eax                 ; local A+0 = the truncated value
 *   484590  jmp 0x484594
 *   484592  fstp st(0)                       ; pops x; the result stays 0
 *   484594  fild dword [esp+4]               ; the result as a number
 *   484598  mov edx, [esi]
 *   48459A  sub esp, 8
 *   48459D  mov [0xA340E4], edx              ; holder->Select()
 *   4845A3  fstp qword [esp]
 *   4845A6  call 0x5A3C00                    ; lua_pushnumber
 *   4845AB  add esp, 8
 *   4845AE  pop esi
 *   4845AF  add esp, 8
 *   4845B2  ret
 */

#include "s4.h"
#include "lua/LuaCore.hpp"
#include "game/CGameClock.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/script/ScriptHelpers.hpp"
#include "game/script/SLuaHolder.hpp"
#include "game/script/ScriptNumberCommands.hpp"

namespace game::script {

namespace {

const uint32_t kRandomSeedOffset = 0x4C;       /* the seed dword of the shared random, in the state object at 0xA32A04 */
const uint32_t kRandomCountOffset = 0x50;      /* the call count dword of the shared random, in the same object */
const uint32_t kFtol = 0x005B043E;             /* _ftol (the CRT thunk the original calls) */
const float kRandomScale = 1.52587890625e-05f; /* 1/65536, the float at 0x5D6534 */
const double kLowerLimit = 1.0;                /* the double at 0x5D6540 */
const double kUpperLimit = 10000.0;            /* the double at 0x5D6538 */

#define S4R_ROLL_X87_CLOBBERS "eax", "ecx", "edx", "st", "st(1)", "st(2)", "memory"

/* one draw of the shared game random: count++, seed = seed * 0x6C078965 + 1, returns the high word of the seed (0..0xFFFF) */
uint32_t DrawHighWord()
{
    uint8_t *state = reinterpret_cast<uint8_t *>(game::CGameClock::Current());
    uint32_t *count = reinterpret_cast<uint32_t *>(state + kRandomCountOffset);
    uint32_t *seed = reinterpret_cast<uint32_t *>(state + kRandomSeedOffset);
    *count = *count + 1u;
    *seed = *seed * 0x6C078965u + 1u;
    return *seed >> 16;
}

/* _ftol(r * (1/65536) * x), with the product in x87 extended precision as the original computes it (fild, fmul, fmul, call
   _ftol). The value is below 10000, so the low dword of the 64-bit result is the number. */
int32_t ScaledRoll(double x, uint32_t r)
{
    const int64_t wide = static_cast<int64_t>(r);
    int32_t result;
    __asm__ volatile("fldl    %[x]\n\t"
                     "fildll  %[wide]\n\t"
                     "fmuls   %[scale]\n\t"
                     "fmulp   %%st, %%st(1)\n\t"
                     "calll   *%[ftol]\n\t"
                     "movl    %%eax, %[result]\n\t"
                     : [result] "=m"(result)
                     : [x] "m"(x), [wide] "m"(wide), [scale] "m"(kRandomScale), [ftol] "m"(kFtol)
                     : S4R_ROLL_X87_CLOBBERS);
    return result;
}

/* selects the holder, pushes the value and returns the Lua state pointer (the eax after lua_pushnumber) */
int PushResult(SLuaHolder *holder, int32_t value)
{
    holder->Select();
    lua::PushNumber(static_cast<double>(value));
    return static_cast<int>(reinterpret_cast<uintptr_t>(SLuaHolder::CurrentState()));
}

} /* namespace */

/* 0x484500 (cdecl; ret 0): one number argument x; pushes a random number in [0, x) when 1.0 <= x <= 10000.0, else 0 */
int CC_CDECL S4R_LuaRandomRoll(void)
{
    SLuaHolder *holder = CGameScriptManager::OfGameRun()->lua;
    holder->Select();
    S4R_LuaCheckArg(holder, 1);
    const double x = lua::ToNumber(lua::GetParam(1));
    int32_t result = 0;
    if (x >= kLowerLimit && x <= kUpperLimit)
        result = ScaledRoll(x, DrawHighWord());
    return PushResult(holder, result);
}

} /* namespace game::script */

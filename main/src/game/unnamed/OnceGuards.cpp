/* game/unnamed/OnceGuards.cpp - the once-guards of OnceGuards.hpp */
#include "msvc6.h"
#include "game/unnamed/OnceGuards.hpp"

namespace {

using ConstructorFunction = void(CC_THISCALL *)(void *self);

/* the once-guard byte at guardAddress (a global of the game) */
inline uint8_t &OnceGuardByte(uintptr_t guardAddress) { return GAME_VAR(uint8_t, guardAddress); }

/* the guard: a byte at guardAddress, a set bit means the constructor has run; the bit is set before the constructor is called, as the original does */
inline void RunOnceGuard(uintptr_t guardAddress, uint8_t bit, uintptr_t objectAddress, uintptr_t constructorAddress)
{
    uint8_t &guard = OnceGuardByte(guardAddress);
    if (guard & bit)
        return;
    guard = static_cast<uint8_t>(guard | bit);
    reinterpret_cast<ConstructorFunction>(constructorAddress)(reinterpret_cast<void *>(objectAddress));
}

} /* namespace */

/* 0x4E9BE0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_4E9BE0(void)
{
    RunOnceGuard(EXE_ADDRESS(0x007B8E78u), 0x01, EXE_ADDRESS(0x007B8E90u), EXE_ADDRESS(0x004E9C00u));
    S4R_NO_TAIL_JUMP();
}

/* 0x4E9D40 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_4E9D40(void)
{
    RunOnceGuard(EXE_ADDRESS(0x007B8E78u), 0x02, EXE_ADDRESS(0x007B8EB0u), EXE_ADDRESS(0x004E9C00u));
    S4R_NO_TAIL_JUMP();
}

/* 0x4E9D90 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_4E9D90(void)
{
    RunOnceGuard(EXE_ADDRESS(0x007B8E78u), 0x04, EXE_ADDRESS(0x007B8EA0u), EXE_ADDRESS(0x004E9C00u));
    S4R_NO_TAIL_JUMP();
}

/* 0x501AE0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_501AE0(void)
{
    RunOnceGuard(EXE_ADDRESS(0x007D2818u), 0x01, EXE_ADDRESS(0x007D2820u), EXE_ADDRESS(0x00431300u));
    S4R_NO_TAIL_JUMP();
}

/* 0x58E4A0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_58E4A0(void)
{
    RunOnceGuard(EXE_ADDRESS(0x00A32A91u), 0x01, EXE_ADDRESS(0x00A32B30u), EXE_ADDRESS(0x0058C4B0u));
    S4R_NO_TAIL_JUMP();
}

/* 0x58E5C0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_58E5C0(void)
{
    RunOnceGuard(EXE_ADDRESS(0x00A32A90u), 0x01, EXE_ADDRESS(0x00A32AC8u), EXE_ADDRESS(0x005915C0u));
    S4R_NO_TAIL_JUMP();
}

/* 0x58E6E0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_58E6E0(void)
{
    RunOnceGuard(EXE_ADDRESS(0x00A32A90u), 0x02, EXE_ADDRESS(0x00A32A68u), EXE_ADDRESS(0x0058E700u));
    S4R_NO_TAIL_JUMP();
}

/* 0x58E8C0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_58E8C0(void)
{
    RunOnceGuard(EXE_ADDRESS(0x00A32A92u), 0x01, EXE_ADDRESS(0x00A32B08u), EXE_ADDRESS(0x0058E8E0u));
    S4R_NO_TAIL_JUMP();
}

/* 0x58EA30 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_58EA30(void)
{
    RunOnceGuard(EXE_ADDRESS(0x00A32AC0u), 0x01, EXE_ADDRESS(0x00A32A98u), EXE_ADDRESS(0x0058EA50u));
    S4R_NO_TAIL_JUMP();
}

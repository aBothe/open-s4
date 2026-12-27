/* game/unnamed/OnceGuards.cpp - the once-guards of OnceGuards.hpp */
#include "msvc6.h"
#include "game/unnamed/OnceGuards.hpp"

namespace {

using ConstructorFunction = void(CC_THISCALL *)(void *self);

/* the guard: a set bit means the constructor has run; the bit is set before the constructor is called, as the original does */
inline void RunOnceGuard(uint8_t &guard, uint8_t bit, uintptr_t objectAddress, uintptr_t constructorAddress)
{
    if (guard & bit)
        return;
    guard = static_cast<uint8_t>(guard | bit);
    reinterpret_cast<ConstructorFunction>(constructorAddress)(reinterpret_cast<void *>(objectAddress));
}

} /* namespace */

/* 0x4E9BE0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_4E9BE0(void)
{
    RunOnceGuard(GAME_VAR(uint8_t, 0x007B8E78), 0x01, 0x007B8E90u, 0x004E9C00u);
    S4R_NO_TAIL_JUMP();
}

/* 0x4E9D40 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_4E9D40(void)
{
    RunOnceGuard(GAME_VAR(uint8_t, 0x007B8E78), 0x02, 0x007B8EB0u, 0x004E9C00u);
    S4R_NO_TAIL_JUMP();
}

/* 0x4E9D90 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_4E9D90(void)
{
    RunOnceGuard(GAME_VAR(uint8_t, 0x007B8E78), 0x04, 0x007B8EA0u, 0x004E9C00u);
    S4R_NO_TAIL_JUMP();
}

/* 0x501AE0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_501AE0(void)
{
    RunOnceGuard(GAME_VAR(uint8_t, 0x007D2818), 0x01, 0x007D2820u, 0x00431300u);
    S4R_NO_TAIL_JUMP();
}

/* 0x58E4A0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_58E4A0(void)
{
    RunOnceGuard(GAME_VAR(uint8_t, 0x00A32A91), 0x01, 0x00A32B30u, 0x0058C4B0u);
    S4R_NO_TAIL_JUMP();
}

/* 0x58E5C0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_58E5C0(void)
{
    RunOnceGuard(GAME_VAR(uint8_t, 0x00A32A90), 0x01, 0x00A32AC8u, 0x005915C0u);
    S4R_NO_TAIL_JUMP();
}

/* 0x58E6E0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_58E6E0(void)
{
    RunOnceGuard(GAME_VAR(uint8_t, 0x00A32A90), 0x02, 0x00A32A68u, 0x0058E700u);
    S4R_NO_TAIL_JUMP();
}

/* 0x58E8C0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_58E8C0(void)
{
    RunOnceGuard(GAME_VAR(uint8_t, 0x00A32A92), 0x01, 0x00A32B08u, 0x0058E8E0u);
    S4R_NO_TAIL_JUMP();
}

/* 0x58EA30 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_58EA30(void)
{
    RunOnceGuard(GAME_VAR(uint8_t, 0x00A32AC0), 0x01, 0x00A32A98u, 0x0058EA50u);
    S4R_NO_TAIL_JUMP();
}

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
    RunOnceGuard(0x007B8E78u, 0x01, 0x007B8E90u, 0x004E9C00u);
    S4R_NO_TAIL_JUMP();
}

/* 0x4E9D40 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_4E9D40(void)
{
    RunOnceGuard(0x007B8E78u, 0x02, 0x007B8EB0u, 0x004E9C00u);
    S4R_NO_TAIL_JUMP();
}

/* 0x4E9D90 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_4E9D90(void)
{
    RunOnceGuard(0x007B8E78u, 0x04, 0x007B8EA0u, 0x004E9C00u);
    S4R_NO_TAIL_JUMP();
}

/* 0x501AE0 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_OnceGuard_501AE0(void)
{
    RunOnceGuard(0x007D2818u, 0x01, 0x007D2820u, 0x00431300u);
    S4R_NO_TAIL_JUMP();
}

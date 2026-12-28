/* game/FlagSelectedIds_Sweep11.cpp - five cdecl id functions of the exe that pick one of two ids by a flag. Each takes three
   stack arguments: the first two are not read by the original; the flag is the byte at esp+0xC. Plain ret, the result in eax.
   The owner is not known, so the functions are free and named after their addresses (see FlagSelectedId_Sweep11.hpp). */
#include "msvc6.h"
#include "game/FlagSelectedId_Sweep11.hpp"

/* 0x570B80 (cdecl, three stack arguments; plain ret; returns eax): 0x396, or 0x3A1 when the flag is set */
uint32_t CC_CDECL S4R_FlagSelectedId_570B80(uint32_t unusedFirst, uint32_t unusedSecond, uint8_t flag)
{
    uint32_t result = game::FlagSelectedId(0x396u, 0xBu, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x570CD0 (cdecl, three stack arguments; plain ret; returns eax): 0x38E, or 0x3B7 when the flag is set */
uint32_t CC_CDECL S4R_FlagSelectedId_570CD0(uint32_t unusedFirst, uint32_t unusedSecond, uint8_t flag)
{
    uint32_t result = game::FlagSelectedId(0x38Eu, 0x29u, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x571110 (cdecl, three stack arguments; plain ret; returns eax): 0x393, or 0x3BB when the flag is set */
uint32_t CC_CDECL S4R_FlagSelectedId_571110(uint32_t unusedFirst, uint32_t unusedSecond, uint8_t flag)
{
    uint32_t result = game::FlagSelectedId(0x393u, 0x28u, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x571140 (cdecl, three stack arguments; plain ret; returns eax): 0x39C, or 0x39D when the flag is set (setne) */
uint32_t CC_CDECL S4R_FlagSelectedId_571140(uint32_t unusedFirst, uint32_t unusedSecond, uint8_t flag)
{
    uint32_t result = game::FlagSelectedId(0x39Cu, 1u, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5712C0 (cdecl, three stack arguments; plain ret; returns eax): 0x38C, or 0x3AC when the flag is set */
uint32_t CC_CDECL S4R_FlagSelectedId_5712C0(uint32_t unusedFirst, uint32_t unusedSecond, uint8_t flag)
{
    uint32_t result = game::FlagSelectedId(0x38Cu, 0x20u, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

/**
 * @file CRandomMaps.cpp
 * @brief CRandomMaps: the getters at vtable slots 3 (0x4F1DA0), 14 (0x4F2F30) and 15 (0x4F2F40).
 */

/*
 * CRandomMaps.cpp - the getters of CRandomMaps (vtable 0x5E8EF8). Slot 3 (0x4F1DA0) is `mov eax, [ecx+0x10]; ret`. Slot 14
 * (0x4F2F30) returns the dword at +0x0C when the byte at +0x04 is set, otherwise 0. Slot 15 (0x4F2F40) returns the dword at
 * +0x08 plus 0xC4 when the byte at +0x04 is set and the dword at +0x08 is not 0, otherwise 0. The field names are guesses.
 */
#include "s4.h"
#include "CRandomMaps.hpp"

uint32_t CRandomMaps::ReturnDword10()
{
    return dword10;
}

/* 0x4F2F30 (thiscall, no arguments; ret 0; vtable slot 14) */
uint32_t CRandomMaps::ReturnDword0CIfFlag04()
{
    if (flag04 == 0)
        return 0;
    return dword0C;
}

/* 0x4F2F40 (thiscall, no arguments; ret 0; vtable slot 15). The +0xC4 is a plain offset added to the value of +0x08. */
uint32_t CRandomMaps::ReturnDword08Plus0xC4IfFlag04()
{
    if (flag04 == 0 || dword08 == 0)
        return 0;
    return dword08 + 0xC4;
}

uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword10(CRandomMaps *self)
{
    const uint32_t result = self->ReturnDword10();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword0CIfFlag04(CRandomMaps *self)
{
    const uint32_t result = self->ReturnDword0CIfFlag04();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword08Plus0xC4IfFlag04(CRandomMaps *self)
{
    const uint32_t result = self->ReturnDword08Plus0xC4IfFlag04();
    S4R_NO_TAIL_JUMP();
    return result;
}

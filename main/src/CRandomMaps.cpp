/**
 * @file CRandomMaps.cpp
 * @brief CRandomMaps: the getter at vtable slot 3 (0x4F1DA0), which returns the dword at +0x10.
 */

/*
 * CRandomMaps.cpp - the slot-3 getter of CRandomMaps (vtable 0x5E8EF8). The whole function is `mov eax, [ecx+0x10]; ret`.
 * The field at +0x10 is not named yet.
 */
#include "s4.h"
#include "CRandomMaps.hpp"

uint32_t CRandomMaps::ReturnDword10()
{
    return *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x10);
}

uint32_t CC_THISCALL S4R_CRandomMaps_ReturnDword10(CRandomMaps *self)
{
    const uint32_t result = self->ReturnDword10();
    S4R_NO_TAIL_JUMP();
    return result;
}

/**
 * @file CMapGeneratorHost.cpp
 * @brief CMapGeneratorHost (slot 0, 0x4F16E0)
 */

#include "s4.h"
#include "game/CMapGeneratorHost.hpp"

/* 0x4F16E0 (thiscall, one argument, ret 4; virtual slot 0): returns 2. The argument is not read. */
int32_t CMapGeneratorHost::Slot0(int32_t unused)
{
    (void)unused;
    return 2;
}

int32_t CC_THISCALL S4R_CMapGeneratorHost_Slot0(CMapGeneratorHost *self, int32_t unused)
{
    auto result = self->Slot0(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

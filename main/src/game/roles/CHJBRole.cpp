/**
 * @file CHJBRole.cpp
 * @brief CHJBRole (slot 39, 0x44E4A0)
 */

#include "s4.h"
#include "game/roles/CHJBRole.hpp"

/* 0x44E4A0 (thiscall, no arguments; ret; virtual slot 39): returns true. */
bool CHJBRole::Slot39()
{
    return true;
}

/* 0x44E490 (thiscall, no arguments, ret; virtual slot 6): returns the dword at the global 0x629C6C. */
int32_t CHJBRole::Slot6()
{
    return GAME_VAR(int32_t, 0x00629C6C);
}

bool CC_THISCALL S4R_CHJBRole_Slot39(CHJBRole *self)
{
    const bool result = self->Slot39();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CHJBRole_Slot6(CHJBRole *self)
{
    const int32_t result = self->Slot6();
    S4R_NO_TAIL_JUMP();
    return result;
}

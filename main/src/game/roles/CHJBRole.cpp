/**
 * @file CHJBRole.cpp
 * @brief CHJBRole (slot 39, 0x44E4A0)
 */

#include "s4.h"
#include "game/roles/CHJBRole.hpp"
#include "game/CObjectList.hpp"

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

/* 0x44E8E0 (thiscall, one argument; ret 4; virtual slot 17 of the second vtable): see the header. The word at +0x12 is read
   from the raw bytes, as the header does not declare it. */
int32_t CHJBRole::Slot17(int32_t amount)
{
    const int32_t goal = ((int32_t (CC_THISCALL *)(CHJBRole *, int32_t))0x00452DF0u)(this, amount);
    if (goal <= 0) {
        return 0;
    }
    const int32_t step = goal <= 3 ? 1 : goal - 3;
    const uint16_t id = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(this) + 0x12);
    const uint8_t *object = reinterpret_cast<const uint8_t *>(game::simulation::CObjectList::Instance()[id]);
    if (object == nullptr) {
        return 0;
    }
    const uint8_t health = object[0x21];
    if (health <= 1) {
        return 0;
    }
    return step < static_cast<int32_t>(health) ? step : static_cast<int32_t>(health) - 1;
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

int32_t CC_THISCALL S4R_CHJBRole_Slot17(CHJBRole *self, int32_t amount)
{
    const int32_t result = self->Slot17(amount);
    S4R_NO_TAIL_JUMP();
    return result;
}

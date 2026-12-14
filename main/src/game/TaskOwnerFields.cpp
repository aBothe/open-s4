/* game/TaskOwnerFields.cpp - the accessors 0x449340, 0x449350 and 0x449360 (see the header). The thunks take the byte argument
   as unsigned and store its low byte, as the original does. */
#include "s4.h"
#include "game/TaskOwnerFields.hpp"

namespace game::simulation {

/* 0x449340 (thiscall, no arguments; ret 0) */
uint32_t GetDwordAt40(void *self)
{
    return *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 0x40);
}

/* 0x449350 (thiscall, one argument; ret 4) */
void SetByteAt2E(void *self, uint8_t value)
{
    *(static_cast<uint8_t *>(self) + 0x2E) = value;
}

/* 0x449360 (thiscall, one argument; ret 4) */
void SetByteAt2F(void *self, uint8_t value)
{
    *(static_cast<uint8_t *>(self) + 0x2F) = value;
}

}

CC_THISCALL uint32_t S4R_TaskOwnerFields_GetDwordAt40(void *self)
{
    return game::simulation::GetDwordAt40(self);
}

CC_THISCALL void S4R_TaskOwnerFields_SetByteAt2E(void *self, unsigned value)
{
    game::simulation::SetByteAt2E(self, static_cast<uint8_t>(value));
}

CC_THISCALL void S4R_TaskOwnerFields_SetByteAt2F(void *self, unsigned value)
{
    game::simulation::SetByteAt2F(self, static_cast<uint8_t>(value));
}

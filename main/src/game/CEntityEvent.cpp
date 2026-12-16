/**
 * @file CEntityEvent.cpp
 * @brief CEntityEvent (game/CEntityEvent.hpp, vtable 0x5C2524): the getter at slot 0
 */

#include "s4.h"
#include "game/CEntityEvent.hpp"

namespace game::simulation {

/* 0x40D8A0 (thiscall, no arguments; ret 0; vtable slot 0): the global at 0x62C724 */
int32_t CEntityEvent::ReturnGlobal62C724()
{
    return GAME_VAR(int32_t, 0x0062C724);
}

} /* namespace game::simulation */

int32_t CC_THISCALL S4R_CEntityEvent_ReturnGlobal62C724(game::simulation::CEntityEvent *self)
{
    const int32_t result = self->ReturnGlobal62C724();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* CWalkingShip.cpp - CWalkingShip (CWalking.hpp): 0x5253C0 */
#include "s4.h"
#include "game/movement/CWalkingShip.hpp"

namespace game {
namespace movement {

/* 0x5253C0 (fastcall, no argument): the walker of the ship kind (RTTI CWalkingShip, vtable 0x5F94AC); kind 4, the int at +0x34 is 0x100 */
CWalking *CWalkingShip::Construct(CWalking *self)
{
    return CWalking::Init(self, (void *)0x005F94AC, 4, 0x100);
}

}
}

CC_FASTCALL game::movement::CWalking *S4R_CWalkingShip_Construct(game::movement::CWalking *self)
{
    return game::movement::CWalkingShip::Construct(self);
}

/* CWalkingCatapult.cpp - CWalkingCatapult (CWalking.hpp): 0x524F00 */
#include "s4.h"
#include "game/movement/CWalkingCatapult.hpp"

namespace game {
namespace movement {

/* 0x524F00 (fastcall, no argument): the walker of the catapult kind (RTTI CWalkingCatapult, vtable 0x5F9460); kind 3, the int at +0x34 is 0x200 */
CWalking *CWalkingCatapult::Construct(CWalking *self)
{
    return CWalking::Init(self, (void *)0x005F9460, 3, 0x200);
}

}
}

CC_FASTCALL game::movement::CWalking *S4R_CWalkingCatapult_Construct(game::movement::CWalking *self)
{
    return game::movement::CWalkingCatapult::Construct(self);
}

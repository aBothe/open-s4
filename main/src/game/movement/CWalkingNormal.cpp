/* CWalkingNormal.cpp - CWalkingNormal (CWalking.hpp): 0x524D90 */
#include "s4.h"
#include "game/movement/CWalkingNormal.hpp"

namespace game {
namespace movement {

/* 0x524D90 (thiscall, one argument): the walker of the normal kind (RTTI CWalkingNormal, vtable 0x5F93C8); kind 0, the int at +0x34 is arg */
CWalking *CWalkingNormal::Construct(CWalking *self, int arg)
{
    return CWalking::Init(self, (void *)0x005F93C8, 0, arg);
}

}
}

CC_THISCALL game::movement::CWalking *S4R_CWalkingNormal_Construct(game::movement::CWalking *self, int arg)
{
    return game::movement::CWalkingNormal::Construct(self, arg);
}

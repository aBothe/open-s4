/* CWalkingWorker.cpp - CWalkingWorker (CWalking.hpp): 0x524E00 */
#include "s4.h"
#include "game/movement/CWalkingWorker.hpp"

namespace game {
namespace movement {

/* 0x524E00 (thiscall, one argument): the walker of the worker kind (RTTI CWalkingWorker, vtable 0x5F9414); kind 0, the int at +0x34 is arg | 0x10 */
CWalking *CWalkingWorker::Construct(CWalking *self, int arg)
{
    return CWalking::Init(self, (void *)0x005F9414, 0, arg | 0x10);
}

}
}

CC_THISCALL game::movement::CWalking *S4R_CWalkingWorker_Construct(game::movement::CWalking *self, int arg)
{
    return game::movement::CWalkingWorker::Construct(self, arg);
}

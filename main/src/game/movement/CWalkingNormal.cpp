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

/* 0x524DD0 (thiscall, one argument): the deleting destructor of CWalkingNormal (vtable 0x5F93C8). It runs the base
   destructor (DestroyBase, through the thunk 0x524DF0) and frees the object when bit 0 of flags is set */
void *CWalkingNormal::DeletingDestructor(CWalking *self, int flags)
{
    return self->DeletingDestructor(flags);
}

/* 0x524DC0 (thiscall, no argument; slot 15 of the vtable 0x5F93C8): the kind of the normal walker, 0 */
int CWalkingNormal::Kind()
{
    return 0;
}

}
}

CC_THISCALL game::movement::CWalking *S4R_CWalkingNormal_Construct(game::movement::CWalking *self, int arg)
{
    return game::movement::CWalkingNormal::Construct(self, arg);
}

CC_THISCALL void *S4R_CWalkingNormal_DeletingDestructor(game::movement::CWalking *self, int flags)
{
    return game::movement::CWalkingNormal::DeletingDestructor(self, flags);
}

CC_THISCALL int S4R_CWalkingNormal_Kind(game::movement::CWalking *self)
{
    (void)self;
    return game::movement::CWalkingNormal::Kind();
}

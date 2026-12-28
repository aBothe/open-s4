/* game/simulation/FlyingEntityBuckets_Sweep2.cpp - the body of ClearGlobal (0x46EDD0), see FlyingEntityBuckets.hpp. */
#include "game/simulation/FlyingEntityBuckets.hpp"

namespace game::simulation {

/* 0x46EDD0 (thiscall, no arguments; ret 0; eax = this): push esi; mov esi, ecx; call 0x46EDE0 (ClearBuckets); mov eax, esi; pop esi; ret. */
FlyingEntityBuckets *FlyingEntityBuckets::ClearBucketsReturnSelf()
{
    ClearBuckets();
    return this;
}

}

game::simulation::FlyingEntityBuckets *CC_THISCALL S4R_FlyingEntityBuckets_ClearBucketsReturnSelf(game::simulation::FlyingEntityBuckets *self)
{
    game::simulation::FlyingEntityBuckets *result = self->ClearBucketsReturnSelf();
    S4R_NO_TAIL_JUMP();
    return result;
}

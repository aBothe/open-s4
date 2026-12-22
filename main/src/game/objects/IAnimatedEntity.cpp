/**
 * @file IAnimatedEntity.cpp
 * @brief IAnimatedEntity (IAnimatedEntity.hpp): the scalar deleting destructor of the animated entity's interface part (0x40D8F0).
 */
#include "s4.h"
#include "game/objects/IAnimatedEntity.hpp"

namespace game::simulation {

/* 0x40D8F0 (thiscall, one stack argument: the flags; ret 4): ScalarDeleting. The destructor body 0x40D8B0 runs on this (called by
   address, as the original does); the block is freed with bit 0 of the flags. */
IAnimatedEntity *IAnimatedEntity::ScalarDeleting(uint32_t flags)
{
    ((void (CC_THISCALL *)(void *))0x0040D8B0)(this);
    if ((flags & 1u) != 0)
        game_delete(this);
    return this;
}

} /* namespace game::simulation */

game::simulation::IAnimatedEntity *CC_THISCALL S4R_IAnimatedEntity_ScalarDeleting(game::simulation::IAnimatedEntity *self, uint32_t flags)
{
    game::simulation::IAnimatedEntity *result = self->ScalarDeleting(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

/**
 * @file IAnimatedEntity.cpp
 * @brief IAnimatedEntity (IAnimatedEntity.hpp): the scalar deleting destructor of the animated entity's interface part (0x40D8F0).
 */
#include "s4.h"
#include "game/objects/IAnimatedEntity.hpp"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

/* 0x40D8F0 (thiscall, one stack argument: the flags; ret 4): ScalarDeleting. The destructor body (DestructBody, 0x40D8B0) runs on
   this; the block is freed with bit 0 of the flags. */
IAnimatedEntity *IAnimatedEntity::ScalarDeleting(uint32_t flags)
{
    DestructBody();
    if ((flags & 1u) != 0)
        game_delete(this);
    return this;
}

/* 0x40D8B0 (thiscall, no arguments; ret 0): see the header. The vptr is stored first; the element loop runs from the begin to the
   end (the end is read first, as the original does); the array is freed from its begin. */
void IAnimatedEntity::DestructBody()
{
    uint8_t *const self = reinterpret_cast<uint8_t *>(this);
    *reinterpret_cast<const void **>(self) = reinterpret_cast<const void *>(0x005C2530u);
    uint8_t *const end = *reinterpret_cast<uint8_t **>(self + 0x3C);
    for (uint8_t *element = *reinterpret_cast<uint8_t **>(self + 0x38); element != end; element += 0x18)
        *reinterpret_cast<const void **>(element) = reinterpret_cast<const void *>(0x005C2524u);
    game_delete(*reinterpret_cast<void **>(self + 0x38));
    *reinterpret_cast<void **>(self + 0x38) = nullptr;
    *reinterpret_cast<void **>(self + 0x3C) = nullptr;
    *reinterpret_cast<void **>(self + 0x40) = nullptr;
    /* ObjectBase::Destruct (0x472570, thiscall, ret 0): the object base's destructor body, not rebuilt */
    S4R_ObjectBase_Destruct(reinterpret_cast<game::simulation::ObjectBase *>(this)); /* 0x472570 */
}

} /* namespace game::simulation */

game::simulation::IAnimatedEntity *CC_THISCALL S4R_IAnimatedEntity_ScalarDeleting(game::simulation::IAnimatedEntity *self, uint32_t flags)
{
    game::simulation::IAnimatedEntity *result = self->ScalarDeleting(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_IAnimatedEntity_DestructBody(game::simulation::IAnimatedEntity *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

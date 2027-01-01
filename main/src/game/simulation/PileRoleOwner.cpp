/*
 * PileRoleOwner.cpp - the transfer copy of PileRoleOwner (PileRoleOwner.hpp), 0x41BA20.
 */
#include "msvc6.h"
#include "game/simulation/PileRoleOwner.hpp"

namespace game::simulation {

/* 0x41BA20 (thiscall, one argument: the source pair; ret 4): the owned flag and the role are copied to this, the source's flag is
   cleared. The role pointer of the source is not cleared (only the flag decides the owner). */
PileRoleOwner *PileRoleOwner::MoveFrom(PileRoleOwner *src)
{
    owned = src->owned;
    src->owned = 0;
    role = src->role;
    return this;
}

}

/* the hook entry */
game::simulation::PileRoleOwner *CC_THISCALL S4R_PileRoleOwner_MoveFrom(game::simulation::PileRoleOwner *self,
                                                                       game::simulation::PileRoleOwner *src)
{
    return self->MoveFrom(src);
}

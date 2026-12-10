/* ISettlerRole.cpp - ISettlerRole (ISettlerRole.hpp): 0x458FE0, 0x444AA0, 0x459750 */
#include "s4.h"
#include "game/roles/ISettlerRole.hpp"
#include "game/ObjectBase.hpp"

namespace game {
namespace roles {

/* 0x458FE0 (thiscall, two arguments: the settler, the value; ret 0xC) */
void ISettlerRole::SetTarget(game::simulation::ObjectBase *settler, int value)
{
    prevPos = settler->pos;
    pos = value;
}

/* 0x444AA0 (thiscall, one argument; ret 4) */
void ISettlerRole::SetWord22(uint16_t value)
{
    word22 = value;
}

/* 0x459750 (thiscall, one argument: the settler; ret 4). The release goes through the virtual slot 16 of the role
   (0x450460 for the hunter), so the derived class's release runs. */
bool ISettlerRole::CheckGoal(game::simulation::ObjectBase *settler)
{
    if (word20 != 0)
        return true;
    ReleaseVirtual(settler, -1);
    return false;
}

}
}

CC_THISCALL void S4R_ISettlerRole_SetTarget(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, int value, int unused)
{
    (void)unused; /* the third argument is pushed by the callers but the original never reads it */
    self->SetTarget(settler, value);
}

CC_THISCALL void S4R_ISettlerRole_SetWord22(game::roles::ISettlerRole *self, int value)
{
    self->SetWord22((uint16_t)value);
}

CC_THISCALL uint8_t S4R_ISettlerRole_CheckGoal(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler)
{
    return self->CheckGoal(settler) ? 1 : 0;
}

/* ISettlerRole.cpp - ISettlerRole (ISettlerRole.hpp): 0x4586C0, 0x458FE0, 0x444AA0, 0x459750 */
#include "s4.h"
#include "game/roles/ISettlerRole.hpp"
#include "game/ObjectBase.hpp"

#define ISETTLER_VTABLE 0x005C67A8   /* the vtable of ISettlerRole (RTTI), stored at +0x00 by the constructor */

namespace game {
namespace roles {

/* 0x4586C0 (thiscall, no arguments; ret 0). The fields are set in the original's order; the bytes +0x0A and +0x0C
   are the array members pad0A and padC. The float walk values are zeroed as the original's dwords (0.0f is 0). */
void ISettlerRole::Construct()
{
    vtable = (void *)ISETTLER_VTABLE;
    state = 0;
    byte5 = 0;
    byte6 = 1;
    byte7 = 1;
    word8 = 0;
    pad0A[0] = 1;
    byteB = 0;
    padC[0] = 0;
    padC[1] = 0;
    short0E = 0;
    short10 = 0;
    word12 = 0;
    word14 = 0;
    pos = 0;
    prevPos = 0;
    word20 = 0;
    word22 = 0;
    walkX = 0.0f;
    walkY = 0.0f;
}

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

CC_THISCALL void S4R_ISettlerRole_Construct(game::roles::ISettlerRole *self)
{
    self->Construct();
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

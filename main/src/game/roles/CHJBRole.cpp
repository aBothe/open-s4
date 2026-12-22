/**
 * @file CHJBRole.cpp
 * @brief CHJBRole (slot 39, 0x44E4A0)
 */

#include "s4.h"
#include "game/roles/settlers/CSquadLeaderRole.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/CHJBRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "msvc6_stream.h"

/* 0x45D250 (thiscall, one argument: the stream; ret 4): the squad leader's dump, not rebuilt here; the HJB dump calls it on its
   own object, as the original does */

/* 0x44E600 (thiscall, one argument: the stream; ret 4). Steps, as the original: 0x45D250 on this and the stream; ' ', 1
   (unsigned), ' '; then the dwords +0x74, +0x78 and +0x7C (unsigned), each as ' ' value ' '. */
void CHJBRole::Dump(msvc6::OStream &stream)
{
    reinterpret_cast<game::roles::settlers::CSquadLeaderRole *>(this)->Dump(stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << field74 << ' ';
    stream << ' ' << field78 << ' ';
    stream << ' ' << field7C << ' ';
}

/* 0x44E690 (thiscall, one argument: the settler; ret 4): see the header. The original's steps: a null settler returns at once;
   0x45B710 (thiscall, one argument, ret 4; the shared goal setter, by address) runs first; then, unless the flag 0x04000000
   is set, the three stores and the call of slot 0 of the object at 0x629BCC. */
void CHJBRole::Slot3(game::simulation::ObjectBase *settler)
{
    if (settler == nullptr)
        return;
    ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x0045B710)(this, settler);
    if (settler->HasFlag(game::simulation::ObjectFlags::OutOfAction))
        return;
    GAME_VAR(uint32_t, 0x0072C41C) = static_cast<uint32_t>(settler->byte20 >> 4);
    GAME_VAR(uint32_t, 0x00629BC8) = static_cast<uint32_t>(settler->id);
    void *object = GAME_VAR(void *, 0x00629BCC);
    ((void (CC_THISCALL *)(void *))VFUNC(object, 0))(object);
}

/* 0x44E4A0 (thiscall, no arguments; ret; virtual slot 39): returns true. */
bool CHJBRole::Slot39()
{
    return true;
}

/* 0x44E490 (thiscall, no arguments, ret; virtual slot 6): returns the dword at the global 0x629C6C. */
int32_t CHJBRole::Slot6()
{
    return GAME_VAR(int32_t, 0x00629C6C);
}

/* 0x44E8E0 (thiscall, one argument; ret 4; virtual slot 17 of the second vtable): see the header. The word at +0x12 is read
   from the raw bytes, as the header does not declare it. */
int32_t CHJBRole::Slot17(int32_t amount)
{
    const int32_t goal = ((int32_t (CC_THISCALL *)(CHJBRole *, int32_t))0x00452DF0u)(this, amount);
    if (goal <= 0) {
        return 0;
    }
    const int32_t step = goal <= 3 ? 1 : goal - 3;
    const uint16_t id = word12;
    const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr) {
        return 0;
    }
    const uint8_t health = object->health;
    if (health <= 1) {
        return 0;
    }
    return step < static_cast<int32_t>(health) ? step : static_cast<int32_t>(health) - 1;
}

void CC_THISCALL S4R_CHJBRole_Slot3(CHJBRole *self, game::simulation::ObjectBase *settler)
{
    self->Slot3(settler);
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CHJBRole_Slot39(CHJBRole *self)
{
    const bool result = self->Slot39();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CHJBRole_Slot6(CHJBRole *self)
{
    const int32_t result = self->Slot6();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CHJBRole_Slot17(CHJBRole *self, int32_t amount)
{
    const int32_t result = self->Slot17(amount);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x44E4B0 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2 of the vtable 0x5C768C (at +0), the scalar
   deleting destructor. The object is freed only with bit 0 of the flags. */
CHJBRole *CHJBRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x44E4D0 (thiscall, no arguments; ret 0): the stores of the original (0x5C7730 at +0, 0x5C7718 at +0x30), then the jump to the
   soldier's destructor body 0x45B2D0, here a call by address (the original's tail jump). */
void CHJBRole::DestructorBody()
{
    vtable = 0x005C7730;
    *reinterpret_cast<uintptr_t *>(reinterpret_cast<uint8_t *>(this) + 0x30) = 0x005C7718;
    ((void (CC_THISCALL *)(void *))0x0045B2D0)(this);
}

CHJBRole *CC_THISCALL S4R_CHJBRole_ScalarDeleting(CHJBRole *self, unsigned flags)
{
    CHJBRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CHJBRole_DestructorBody(CHJBRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CHJBRole_Dump(CHJBRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

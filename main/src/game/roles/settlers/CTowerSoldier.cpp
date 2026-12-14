/* game/roles/settlers/CTowerSoldier.cpp - CTowerSoldier (CTowerSoldier.hpp): 0x45E8B0 (the stream constructor, Load) and
   0x45E880 (the scalar deleting destructor, ScalarDelete). Rebuilt here; the other functions of the class are not.

   The stream constructor's exception frame (handler 0x5B3C28) only restores the exception chain; the rebuilt code
   unwinds natively, and no destructor of a member needs to run (the object has no members with destructors).
   Checked: checkrets, the romans1 seed trace (identical with the two hooks left out), random-map.ps1. Not logged in
   any test run, so the functions are verified by reading and the gates only. */

#include "s4.h"
#include "game/roles/settlers/CTowerSoldier.hpp"

/* the vtable the stream constructor stores after the base load */
#define TOWER_SOLDIER_VTABLE   0x005C9A1C
/* the vtable the base destructor 0x45E8A0 stores (ISettlerRole) */
#define ISETTLER_BASE_VTABLE   0x005C67A8

namespace game {
namespace roles {
namespace settlers {

/* 0x45E8B0 (thiscall, one argument: the stream; ret 4; returns this) */
CTowerSoldier &CTowerSoldier::Load(msvc6::IStream &stream)
{
    ISettlerRole::Load(stream);
    *reinterpret_cast<uintptr_t *>(this) = TOWER_SOLDIER_VTABLE;

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        ThrowSettlerLoadError();

    byte2C = ReadByteField(stream);
    RawByte(0x2D) = ReadByteField(stream);
    RawByte(0x2E) = ReadByteField(stream);
    RawByte(0x2F) = ReadByteField(stream);
    stream >> &field30;
    return *this;
}

/* 0x45E880 (thiscall, one argument: the flags; ret 4; returns this) */
CTowerSoldier *CTowerSoldier::ScalarDelete(unsigned flags)
{
    *reinterpret_cast<uintptr_t *>(this) = ISETTLER_BASE_VTABLE;
    if (flags & 1)
        game_delete(this);
    return this;
}

/* the type id global of the class (0x62C0C0; nothing in this tree writes it) */
#define TOWER_SOLDIER_TYPE_ID  GAME_VAR(int, 0x0062C0C0)

/* 0x45E870 (virtual slot 0; thiscall; ret 0) */
int CTowerSoldier::TypeId()
{
    return TOWER_SOLDIER_TYPE_ID;
}

/* 0x45E850 (virtual slot 7; thiscall, one argument; ret 4): the original is a bare return */
void CTowerSoldier::Slot7(game::simulation::ObjectBase *target)
{
    (void)target;
}

/* 0x45E860 (virtual slot 18; thiscall; ret 0) */
int CTowerSoldier::Kind()
{
    return 0x16;
}

} /* namespace settlers */
} /* namespace roles */
} /* namespace game */

/* hook entry: 0x45E870 (see TypeId) */
CC_THISCALL int S4R_CTowerSoldier_TypeId(game::roles::settlers::CTowerSoldier *self)
{
    const int result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45E850 (see Slot7) */
CC_THISCALL void S4R_CTowerSoldier_Slot7(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *target)
{
    self->Slot7(target);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45E860 (see Kind) */
CC_THISCALL int S4R_CTowerSoldier_Kind(game::roles::settlers::CTowerSoldier *self)
{
    const int result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45E8B0 (thiscall, one argument: the stream; ret 4); returns the role */
CC_THISCALL void *S4R_CTowerSoldier_Load(game::roles::settlers::CTowerSoldier *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* hook entry: 0x45E880 (thiscall, one argument: the flags; ret 4; returns this) */
CC_THISCALL game::roles::settlers::CTowerSoldier *S4R_CTowerSoldier_ScalarDelete(game::roles::settlers::CTowerSoldier *self, unsigned flags)
{
    game::roles::settlers::CTowerSoldier *result = self->ScalarDelete(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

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

} /* namespace settlers */
} /* namespace roles */
} /* namespace game */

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

/* game/roles/settlers/CTowerSoldier.cpp - CTowerSoldier (CTowerSoldier.hpp): 0x45E8B0 (the stream constructor, Load) and
   0x45E880 (the scalar deleting destructor, ScalarDelete). Rebuilt here; the other functions of the class are not.

   The stream constructor's exception frame (handler 0x5B3C28) only restores the exception chain; the rebuilt code
   unwinds natively, and no destructor of a member needs to run (the object has no members with destructors).
   Checked: checkrets, the romans1 seed trace (identical with the two hooks left out), random-map.ps1. Not logged in
   any test run, so the functions are verified by reading and the gates only. */

#include "s4.h"
#include "game/roles/settlers/CTowerSoldier.hpp"
#include "game/ObjectIds.hpp"
#include "game/roles/settlers/SettlerConstants.hpp"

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

/* 0x45EA60 (virtual slot 3; thiscall, one argument; ret 4): the original is a bare return */
void CTowerSoldier::Slot3(game::simulation::ObjectBase *settler)
{
    (void)settler;
}

/* 0x45EA70 (virtual slot 11; thiscall, one argument; ret 4) */
void CTowerSoldier::Reset(game::simulation::ObjectBase *settler)
{
    word12 = settler->id;
    reinterpret_cast<uint8_t *>(settler)[0x46] = 10;
    byte2C = 0;
    RawByte(0x2D) = 0;
    RawByte(0x2E) = 0;
}

/* 0x45EEF0 (virtual slot 16; thiscall, two arguments; ret 8; returns false) */
uint8_t CTowerSoldier::Release(game::simulation::ObjectBase *settler, int value)
{
    (void)value;
    if (word20 != 0) {
        game::simulation::ObjectBase *target = g_objects[word20];
        void *role = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(target) + 0x58);
        ((void (CC_THISCALL *)(void *, unsigned))VFUNC(role, 20))(role, settler->id);
        word20 = 0;
    }
    return 0;
}

/* 0x45EAC0 (virtual slot 10; thiscall, one argument: the settler; ret 4): the cursor at +0x5C plus 8 goes to SetCursor.
   Then the state +0x04 selects: 16 sets the settler's task to the role's byte +0x06, 17 sets it to 1; other states do
   nothing. */
void CTowerSoldier::LogicStep(game::simulation::ObjectBase *settler)
{
    uint8_t *s = reinterpret_cast<uint8_t *>(settler);
    uint32_t cursor = *reinterpret_cast<uint32_t *>(s + SETTLER_QUEUE_NODE);
    SetCursor(settler, reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(cursor + 8)));

    switch (state) {
    case 16:
        settler->SetTaskByManager(byte6);
        break;
    case 17:
        settler->SetTaskByManager(1);
        break;
    default:
        break;
    }
}

/* 0x45F580 (virtual slot 17; thiscall, one argument; ret 4) */
void CTowerSoldier::Slot17(int unused)
{
    (void)unused;
    const uint8_t *object = GAME_VAR(uint8_t *, 0x00A32A04);
    field30 = *reinterpret_cast<const uint32_t *>(object + 0x20);
}

/* 0x45EEA0 (virtual slot 9; thiscall, one argument; ret 4). The same as CSlaveRole::ReleaseStep. */
void CTowerSoldier::ReleaseStep(game::simulation::ObjectBase *settler)
{
    auto deref = [](uint32_t address) -> uint32_t {
        return *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(address));
    };
    uint8_t *s = reinterpret_cast<uint8_t *>(settler);
    uint32_t *cursor = reinterpret_cast<uint32_t *>(s + 0x5C);
    *cursor = deref(*cursor);
    uint32_t record = *reinterpret_cast<uint32_t *>(s + 0x58);
    uint32_t next = deref(record + 4);
    if (*cursor == next)
        *cursor = (record != 0) ? deref(next) : 0;
    ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 10))(this, settler);
}

/* 0x45EA90 (virtual slot 5; thiscall, one argument; ret 4; returns the walk). The same as CSlaveRole::CreateWalk. */
game::movement::CWalking *CTowerSoldier::CreateWalk(game::simulation::ObjectBase *settler)
{
    const int kind = (uint8_t)settler->byte20 >> 4;
    game::movement::CWalking *walk = game::movement::CWalking::Create(0, kind);
    walk->SetPosition(-1, 0);
    return walk;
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

#define ORIG_458920  ((void (CC_THISCALL *)(void *, void *))0x00458920)

/* 0x45E990 (virtual slot 1; thiscall, one argument: the stream; ret 4): the base dump, then " 1 ", then the bytes +0x2C to
   +0x2F as ints and the dword +0x30 as unsigned, each surrounded by spaces. */
void game::roles::settlers::CTowerSoldier::Dump(msvc6::OStream &stream)
{
    ORIG_458920(this, &stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (int)(byte2C) << (char)(' ');
    s << (char)(' ') << (int)(RawByte(0x2D)) << (char)(' ');
    s << (char)(' ') << (int)(RawByte(0x2E)) << (char)(' ');
    s << (char)(' ') << (int)(RawByte(0x2F)) << (char)(' ');
    s << (char)(' ') << (unsigned)(field30) << (char)(' ');
}

/* hook entry: 0x45E990 (see Dump) */
CC_THISCALL void S4R_CTowerSoldier_Dump(game::roles::settlers::CTowerSoldier *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EAC0 (see LogicStep) */
CC_THISCALL void S4R_CTowerSoldier_LogicStep(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EEF0 (see Release) */
CC_THISCALL uint8_t S4R_CTowerSoldier_Release(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler, int value)
{
    const uint8_t result = self->Release(settler, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45F580 (see Slot17) */
CC_THISCALL void S4R_CTowerSoldier_Slot17(game::roles::settlers::CTowerSoldier *self, int unused)
{
    self->Slot17(unused);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EEA0 (see ReleaseStep) */
CC_THISCALL void S4R_CTowerSoldier_ReleaseStep(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->ReleaseStep(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EA60 (see Slot3) */
CC_THISCALL void S4R_CTowerSoldier_Slot3(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->Slot3(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EA70 (see Reset) */
CC_THISCALL void S4R_CTowerSoldier_Reset(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->Reset(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EA90 (see CreateWalk) */
CC_THISCALL game::movement::CWalking *S4R_CTowerSoldier_CreateWalk(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    game::movement::CWalking *walk = self->CreateWalk(settler);
    S4R_NO_TAIL_JUMP();
    return walk;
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

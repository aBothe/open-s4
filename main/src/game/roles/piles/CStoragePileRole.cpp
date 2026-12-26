/* CStoragePileRole.cpp - CStoragePileRole (CStoragePileRole.hpp): 0x41B490 (TypeId), 0x41C3A0 (Save), 0x41C3D0 (Attach),
   0x41B4A0 (ScalarDeleting), 0x41B4C0 (BaseDestructor). Rebuilt: the stream constructor 0x41C320 (ConstructForLoad) (it reads the version and
   throws the game's exception otherwise). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/piles/CStoragePileRole.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/objects/CPile.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/map/CellObjectList.hpp"

/* game globals */
#define STORAGE_VERSION        1                                          /* the version value of the save text (and of the stream constructor) */

/* original functions still called (their stack cleanup as in the disassembly) */

namespace game {
namespace roles {
namespace piles {

/* 0x41B490 (thiscall, no arguments; ret 0): slot 0, the type id */
int CStoragePileRole::TypeId()
{
    return CStoragePileRole::GlobalTypeId();
}

/* 0x41C3A0 (thiscall, one argument: the stream; ret 4): slot 1, the save. The interface's save, then " 1 " */
void CStoragePileRole::Save(msvc6::OStream &stream)
{
    S4R_IPileRole_Dump(this, &stream); /* 0x41BE90: IPileRole::Dump */
    stream << (char)(' ') << (unsigned)(STORAGE_VERSION) << (char)(' ');
}

/* 0x41C3D0 (thiscall, one argument: the pile; ret 4): slot 9, the attach of the storage role */
void CStoragePileRole::Attach(game::simulation::CPile *pile)
{
    IPileRole::Attach(pile);
    pile->roleType = game::simulation::PileRoleType::Storage;
    pile->flag50 = 1;
    S4R_AddToCellList(pile, static_cast<uint32_t>(-1), 0);
}

/* 0x41B4A0 (thiscall, one argument: the flags; ret 4): slot 19, the scalar deleting destructor */
CStoragePileRole *CStoragePileRole::ScalarDeleting(uint8_t flags)
{
    BaseDestructor();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x41B4C0 (thiscall, no arguments; ret 0): the body of the destructor; the object's vptr becomes the IPileRole vptr */
void CStoragePileRole::BaseDestructor()
{
    *reinterpret_cast<uintptr_t *>(this) = game::roles::IPileRole::kVtable;
}

}
}
}

CC_THISCALL int S4R_CStoragePileRole_TypeId(game::roles::piles::CStoragePileRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CStoragePileRole_Save(game::roles::piles::CStoragePileRole *self, void *stream)
{
    self->Save(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CStoragePileRole_Attach(game::roles::piles::CStoragePileRole *self, game::simulation::CPile *pile)
{
    self->Attach(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::piles::CStoragePileRole *S4R_CStoragePileRole_ScalarDeleting(game::roles::piles::CStoragePileRole *self, uint8_t flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CStoragePileRole_BaseDestructor(game::roles::piles::CStoragePileRole *self)
{
    self->BaseDestructor();
    S4R_NO_TAIL_JUMP();
}

/* 0x41C320 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IPileRole::LoadBase (0x41BE40) runs first;
   the unwind action is IPileRole::SetVtableOnly (0x4193D0). */
game::roles::piles::CStoragePileRole *game::roles::piles::CStoragePileRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadBase(stream);

    msvc6::UnwindGuard onThrow([this] { IPileRole::SetVtableOnly(); });
    *reinterpret_cast<uintptr_t *>(this) = kVtable;

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    onThrow.Dismiss();
    return this;
}

game::roles::piles::CStoragePileRole *CC_THISCALL S4R_CStoragePileRole_ConstructForLoad(game::roles::piles::CStoragePileRole *self, void *stream)
{
    game::roles::piles::CStoragePileRole *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

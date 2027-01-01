/* CStoragePileRole.cpp - CStoragePileRole (CStoragePileRole.hpp): 0x41B490 (TypeId), 0x41C3A0 (Dump, the save), 0x41C3D0 (Attach),
   0x41B4A0 (the destructor, slot 19), 0x41C320 (the load constructor). */
#include "msvc6_heap.h"
#include "msvc6.h"
#include "game/roles/piles/CStoragePileRole.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/objects/CPile.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/map/CellObjectList.hpp"

/* game globals */
#define STORAGE_VERSION        1                                          /* the version value of the save text (and of the stream constructor) */

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace piles {

/* 0x41B490 (thiscall, no arguments; ret 0): slot 0, the type id */
int CStoragePileRole::TypeId()
{
    return CStoragePileRole::GlobalTypeId();
}

/* 0x41C3A0 (thiscall, one argument: the stream; ret 4; slot 1): the save. The interface's dump, then " 1 " */
void CStoragePileRole::Dump(io::stream::TextWriter &stream)
{
    IPileRole::Dump(stream); /* 0x41BE90: the base dump */
    stream << (char)(' ') << (unsigned)(STORAGE_VERSION) << (char)(' ');
}

/* 0x41C3D0 (thiscall, one argument: the pile; ret 4): slot 9, the attach of the storage role. Returns the pile. */
uint32_t CStoragePileRole::Attach(game::simulation::CPile *pile)
{
    pile->roleType = game::simulation::PileRoleType::Storage;
    pile->flag50 = 1;
    S4R_AddToCellList(pile, static_cast<uint32_t>(-1), 0);
    return IPileRole::Attach(pile); /* 0x41BFB0: the interface attach (no work; its result is the pile) */
}

/* 0x41C320 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IPileRole::LoadBase (0x41BE40) runs first,
   then the version (an unsigned int, must be 1; else the invalid-map exception). */
CStoragePileRole *CStoragePileRole::ConstructForLoad(io::stream::TextReader &stream)
{
    LoadBase(stream);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    return this;
}

}
}
}

/* the hook thunks: each calls the class's body qualified, so the overrides of the derived classes do not run */

CC_THISCALL int S4R_CStoragePileRole_TypeId(game::roles::piles::CStoragePileRole *self)
{
    auto result = self->game::roles::piles::CStoragePileRole::TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CStoragePileRole_Save(game::roles::piles::CStoragePileRole *self, void *stream)
{
    self->game::roles::piles::CStoragePileRole::Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CStoragePileRole_Attach(game::roles::piles::CStoragePileRole *self, game::simulation::CPile *pile)
{
    auto result = self->game::roles::piles::CStoragePileRole::Attach(pile);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x41B4A0 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor. The destructor body is the compiler's
   (no fields); bit 0 of the flags frees the block through the game's operator delete. */
CC_THISCALL game::roles::piles::CStoragePileRole *S4R_CStoragePileRole_ScalarDeleting(game::roles::piles::CStoragePileRole *self, uint8_t flags)
{
    self->game::roles::piles::CStoragePileRole::~CStoragePileRole();
    if ((flags & 1) != 0)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL game::roles::piles::CStoragePileRole *S4R_CStoragePileRole_ConstructForLoad(game::roles::piles::CStoragePileRole *self, void *stream)
{
    /* the object is constructed in place (the vptr is the compiler's), then the load runs on it */
    game::roles::piles::CStoragePileRole *result = new (self) game::roles::piles::CStoragePileRole();
    result->ConstructForLoad(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

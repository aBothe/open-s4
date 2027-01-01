/* game/roles/piles/CBuildingSitePileRole.cpp - CBuildingSitePileRole (CBuildingSitePileRole.hpp): 0x4196D0 (TypeId), 0x4197A0 (slot 2),
   0x419740 (slot 9, Attach), 0x419760 (slot 16), 0x419780 (slot 17), 0x4196E0 (slot 19, the destructor), 0x419710 (slot 1, Dump: IPileRole::Dump,
   then ' ' 1 ' '), 0x419650 (the load constructor).
   CObjectList, the pile helpers 0x41A690, 0x41A790 and 0x41AA50 and the original 0x420300 are the original's. */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/piles/CBuildingSitePileRole.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/tasks/TaskEntryList.hpp"
#include "game/map/CellObjectList.hpp"

using game::simulation::CObjectList;

/* the pile's virtual slot 15 is ObjectBase::ReturnZero15 (0x40D6F0, ret 0) */
#define PILE_VT_RETURNZERO15(p) ((p)->CallSlot15())

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace piles {

/* 0x4196D0 (thiscall, no arguments; ret 0) */
int CBuildingSitePileRole::TypeId()
{
    return CBuildingSitePileRole::GlobalTypeId();
}

/* 0x4197A0 (thiscall, one argument: the pile, read from the stack; ret 8; the second argument is not read) */
void CBuildingSitePileRole::Slot2(game::simulation::CPile *pile, uint32_t unused)
{
    (void)unused;
    void *entry = CObjectList::Instance()[pile->linkedObjectId];
    unsigned value = PILE_VT_RETURNZERO15(pile);
    static_cast<game::simulation::CBuilding *>(entry)->ReleaseToRole(value);
}

/* 0x419740 (thiscall, one argument: the pile; ret 4): the interface attach, then the pile's role type and flag. Returns the pile. */
uint32_t CBuildingSitePileRole::Attach(game::simulation::CPile *pile)
{
    pile->roleType = game::simulation::PileRoleType::BuildingSite;                     /* +0x48 of the pile */
    pile->flag50 = 0;
    return IPileRole::Attach(pile);         /* 0x41BFB0: the interface attach (no work; its result is the pile) */
}

/* 0x419760 (thiscall, one argument: the pile; ret 4) */
void CBuildingSitePileRole::Slot16(game::simulation::CPile *pile)
{
    S4R_ReleaseTaskLists(pile);
    pile->flag50 = 1;
    S4R_AddToCellList(pile, static_cast<uint32_t>(-1), 0);
}

/* 0x419780 (thiscall, one argument: the pile; ret 4) */
void CBuildingSitePileRole::Slot17(game::simulation::CPile *pile)
{
    S4R_ReleaseTaskLists(pile);
    S4R_RemoveIfListed(pile, static_cast<uint32_t>(0));
    pile->flag50 = 0;
}

/* 0x419710 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. The base's dump, then ' ' 1 ' ' */
void CBuildingSitePileRole::Dump(io::stream::TextWriter &os)
{
    IPileRole::Dump(os);
    os << ' '; os << 1u; os << ' ';
}

/* 0x419650 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IPileRole::LoadBase (0x41BE40) runs first,
   then the version (an unsigned int, must be 1; else the invalid-map exception). */
CBuildingSitePileRole *CBuildingSitePileRole::ConstructForLoad(io::stream::TextReader &stream)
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

CC_THISCALL int S4R_CBuildingSitePileRole_TypeId(game::roles::piles::CBuildingSitePileRole *self)
{
    auto result = self->game::roles::piles::CBuildingSitePileRole::TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSitePileRole_Slot2(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile, uint32_t unused)
{
    self->game::roles::piles::CBuildingSitePileRole::Slot2(pile, unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CBuildingSitePileRole_Attach(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile)
{
    auto result = self->game::roles::piles::CBuildingSitePileRole::Attach(pile);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSitePileRole_Slot16(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CBuildingSitePileRole::Slot16(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSitePileRole_Slot17(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CBuildingSitePileRole::Slot17(pile);
    S4R_NO_TAIL_JUMP();
}

/* 0x4196E0 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor. The destructor body is the compiler's
   (no fields); bit 0 of the flags frees the block through the game's operator delete. */
CC_THISCALL game::roles::piles::CBuildingSitePileRole *S4R_CBuildingSitePileRole_ScalarDeleting(game::roles::piles::CBuildingSitePileRole *self, uint8_t flags)
{
    self->game::roles::piles::CBuildingSitePileRole::~CBuildingSitePileRole();
    if ((flags & 1) != 0)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL void S4R_CBuildingSitePileRole_Dump(game::roles::piles::CBuildingSitePileRole *self, void *stream)
{
    self->game::roles::piles::CBuildingSitePileRole::Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::piles::CBuildingSitePileRole *S4R_CBuildingSitePileRole_ConstructForLoad(game::roles::piles::CBuildingSitePileRole *self, void *stream)
{
    /* the object is constructed in place (the vptr is the compiler's), then the load runs on it */
    game::roles::piles::CBuildingSitePileRole *result = new (self) game::roles::piles::CBuildingSitePileRole();
    result->ConstructForLoad(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

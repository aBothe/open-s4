/* CDeliverPileRole.cpp - CDeliverPileRole (CDeliverPileRole.hpp): 0x4198D0 (TypeId), 0x419910 (Dump, the save), 0x419A20 (slot 2, ReleaseTarget),
   0x419940 (slot 9, Attach), 0x4199B0 (slot 10, DeliverStep), 0x419960 (slot 16, Stop), 0x419980 (slot 17, Restart), 0x4198E0 (slot 19, the
   destructor), 0x419850 (the load constructor). */
#include "msvc6_heap.h"
#include "msvc6.h"
#include "game/roles/piles/CDeliverPileRole.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/ObjectBase.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/tasks/TaskEntryList.hpp"
#include "game/map/CellObjectList.hpp"
#include "game/map/Landscape.hpp"

using game::simulation::CObjectList;

/* game globals */
#define DELIVER_VERSION        1                                          /* the version value of the save text (and of the stream constructor) */

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace piles {

/* 0x4198D0 (thiscall, no arguments; ret 0): slot 0, the type id */
int CDeliverPileRole::TypeId()
{
    return CDeliverPileRole::GlobalTypeId();
}

/* 0x419910 (thiscall, one argument: the stream; ret 4; slot 1): the save. The interface's dump, then " 1 " */
void CDeliverPileRole::Dump(io::stream::TextWriter &stream)
{
    IPileRole::Dump(stream); /* 0x41BE90: the base dump */
    stream << (char)(' ') << (unsigned)(DELIVER_VERSION) << (char)(' ');
}

/* 0x419A20 (thiscall, two arguments: the pile, an unused int; ret 8): slot 2. The pile's target object (word +0x52) is released
   through the building's method, when it is a building (kind 8). The role itself is not read. */
void CDeliverPileRole::Slot2(game::simulation::CPile *pile, uint32_t unused)
{
    (void)unused;
    unsigned id = pile->linkedObjectId;
    game::simulation::ObjectBase *building = CObjectList::Instance()[id];
    if (building != nullptr && building->kind == game::simulation::ObjectKind::Building) {
        int value = static_cast<int>(pile->CallSlot15());
        static_cast<game::simulation::CBuilding *>(building)->ReleaseToRole(static_cast<uint32_t>(value));
    }
}

/* 0x419940 (thiscall, one argument: the pile; ret 4): slot 9, the attach of the deliver role. Returns the pile. */
uint32_t CDeliverPileRole::Attach(game::simulation::CPile *pile)
{
    pile->roleType = game::simulation::PileRoleType::Deliver;
    pile->flag50 = 1;
    return IPileRole::Attach(pile); /* 0x41BFB0: the interface attach (no work; its result is the pile) */
}

/* 0x4199B0 (thiscall, one argument: the pile; ret 4): slot 10, the deliver step. Returns at once while the pile's flag at +0x50 is
   set. When the pile's byte +0x47 plus its amount byte +0x45 is below 8: the cell's object id gives the record; a zero record
   index returns without the task call; else the target object gets (the pile's word +0x52, the pile's slot 15 value). Then the
   pile's task is set to 0x1F. */
void CDeliverPileRole::Slot10(game::simulation::CPile *pile)
{
    if (pile->flag50 != 0)
        return;
    if (pile->reservedRoomCount + pile->amountByte < game::simulation::CPile::kCapacity) {
        unsigned cell = S4R_ObjectBase_CellIndex(reinterpret_cast<game::simulation::ObjectBase *>(pile));
        unsigned id = game::map::Landscape::Get().TileIds()[cell];
        unsigned index = PileTargetIndex(id);
        if (index == 0)
            return;
        void *target = PileTargetOf(index);
        unsigned linkedObjectId = pile->linkedObjectId;
        int value = static_cast<int>(pile->CallSlot15());
        static_cast<game::ecosector::CEcoSector *>(target)->PushToKindQueue(linkedObjectId, static_cast<uint32_t>(value));
    }
    pile->RegisterForLogicUpdate(0x1F);
}

/* 0x419960 (thiscall, one argument: the pile; ret 4): slot 16. The pile's cleanup, the flag at +0x50 is set, then the pile's
   step with (-1, 0). */
void CDeliverPileRole::Slot16(game::simulation::CPile *pile)
{
    S4R_ReleaseTaskLists(pile);
    pile->flag50 = 1;
    S4R_AddToCellList(pile, static_cast<uint32_t>(-1), 0);
}

/* 0x419980 (thiscall, one argument: the pile; ret 4): slot 17. The pile's cleanup, the reset with 0, the flag at +0x50 is
   cleared and the pile's task is set to 0x1F. */
void CDeliverPileRole::Slot17(game::simulation::CPile *pile)
{
    S4R_ReleaseTaskLists(pile);
    S4R_RemoveIfListed(pile, static_cast<uint32_t>(0));
    pile->flag50 = 0;
    pile->RegisterForLogicUpdate(0x1F);
}

/* 0x419850 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IPileRole::LoadBase (0x41BE40) runs first,
   then the version (an unsigned int, must be 1; else the invalid-map exception). */
CDeliverPileRole *CDeliverPileRole::ConstructForLoad(io::stream::TextReader &stream)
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

CC_THISCALL int S4R_CDeliverPileRole_TypeId(game::roles::piles::CDeliverPileRole *self)
{
    auto result = self->game::roles::piles::CDeliverPileRole::TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDeliverPileRole_Save(game::roles::piles::CDeliverPileRole *self, void *stream)
{
    self->game::roles::piles::CDeliverPileRole::Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDeliverPileRole_ReleaseTarget(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile, uint32_t unused)
{
    self->game::roles::piles::CDeliverPileRole::Slot2(pile, unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CDeliverPileRole_Attach(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile)
{
    auto result = self->game::roles::piles::CDeliverPileRole::Attach(pile);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDeliverPileRole_DeliverStep(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CDeliverPileRole::Slot10(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDeliverPileRole_Stop(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CDeliverPileRole::Slot16(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDeliverPileRole_Restart(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CDeliverPileRole::Slot17(pile);
    S4R_NO_TAIL_JUMP();
}

/* 0x4198E0 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor. The destructor body is the compiler's
   (no fields); bit 0 of the flags frees the block through the game's operator delete. */
CC_THISCALL game::roles::piles::CDeliverPileRole *S4R_CDeliverPileRole_ScalarDeleting(game::roles::piles::CDeliverPileRole *self, uint8_t flags)
{
    self->game::roles::piles::CDeliverPileRole::~CDeliverPileRole();
    if ((flags & 1) != 0)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL game::roles::piles::CDeliverPileRole *S4R_CDeliverPileRole_ConstructForLoad(game::roles::piles::CDeliverPileRole *self, void *stream)
{
    /* the object is constructed in place (the vptr is the compiler's), then the load runs on it */
    game::roles::piles::CDeliverPileRole *result = new (self) game::roles::piles::CDeliverPileRole();
    result->ConstructForLoad(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

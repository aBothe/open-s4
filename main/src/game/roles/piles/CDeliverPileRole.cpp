/* CDeliverPileRole.cpp - CDeliverPileRole (CDeliverPileRole.hpp): 0x4198D0 (TypeId), 0x419910 (Save), 0x419A20 (ReleaseTarget),
   0x419940 (Attach), 0x4199B0 (DeliverStep), 0x419960 (Stop), 0x419980 (Restart), 0x4198E0 (ScalarDeleting), 0x419900 (BaseDestructor).
   Rebuilt: the stream constructor 0x419850 (ConstructForLoad) (it reads the version and throws the game's exception otherwise). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/piles/CDeliverPileRole.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/ObjectBase.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/tasks/TaskEntryList.hpp"
#include "game/map/CellObjectList.hpp"
#include "game/map/Landscape.hpp"

using game::simulation::CObjectList;

/* game globals */
#define DELIVER_VERSION        1                                          /* the version value of the save text (and of the stream constructor) */

/* original functions still called (their stack cleanup as in the disassembly) */

namespace game {
namespace roles {
namespace piles {

namespace {


}

/* 0x4198D0 (thiscall, no arguments; ret 0): slot 0, the type id */
int CDeliverPileRole::TypeId()
{
    return CDeliverPileRole::GlobalTypeId();
}

/* 0x419910 (thiscall, one argument: the stream; ret 4): slot 1, the save. The interface's save, then " 1 " */
void CDeliverPileRole::Save(msvc6::OStream &stream)
{
    S4R_IPileRole_Dump(this, &stream); /* 0x41BE90: IPileRole::Dump */
    stream << (char)(' ') << (unsigned)(DELIVER_VERSION) << (char)(' ');
}

/* 0x419A20 (thiscall, two arguments: the pile, an unused int; ret 8): slot 2. The pile's target object (word +0x52) is released
   through the building's method, when it is a building (kind 8). The role itself is not read. */
void CDeliverPileRole::ReleaseTarget(game::simulation::CPile *pile, int unused)
{
    (void)unused;
    unsigned id = pile->linkedObjectId;
    game::simulation::ObjectBase *building = CObjectList::Instance()[id];
    if (building != nullptr && building->kind == game::simulation::ObjectKind::Building) {
        int value = static_cast<int>(pile->CallSlot15());
        static_cast<game::simulation::CBuilding *>(building)->ReleaseToRole(static_cast<uint32_t>(value));
    }
}

/* 0x419940 (thiscall, one argument: the pile; ret 4): slot 9, the attach of the deliver role */
void CDeliverPileRole::Attach(game::simulation::CPile *pile)
{
    IPileRole::Attach(pile);
    pile->roleType = game::simulation::PileRoleType::Deliver;
    pile->flag50 = 1;
}

/* 0x4199B0 (thiscall, one argument: the pile; ret 4): slot 10, the deliver step. Returns at once while the pile's flag at +0x50
   is set. When the pile's byte +0x47 plus its amount byte +0x45 is below 8: the cell's object id gives the record; a zero record
   index returns without the task call; else the target object gets (the pile's word +0x52, the pile's slot 15 value). Then the
   pile's task is set to 0x1F. */
void CDeliverPileRole::DeliverStep(game::simulation::CPile *pile)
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
void CDeliverPileRole::Stop(game::simulation::CPile *pile)
{
    S4R_ReleaseTaskLists(pile);
    pile->flag50 = 1;
    S4R_AddToCellList(pile, static_cast<uint32_t>(-1), 0);
}

/* 0x419980 (thiscall, one argument: the pile; ret 4): slot 17. The pile's cleanup, the reset with 0, the flag at +0x50 is
   cleared and the pile's task is set to 0x1F. */
void CDeliverPileRole::Restart(game::simulation::CPile *pile)
{
    S4R_ReleaseTaskLists(pile);
    S4R_RemoveIfListed(pile, static_cast<uint32_t>(0));
    pile->flag50 = 0;
    pile->RegisterForLogicUpdate(0x1F);
}

/* 0x4198E0 (thiscall, one argument: the flags; ret 4): slot 19, the scalar deleting destructor */
CDeliverPileRole *CDeliverPileRole::ScalarDeleting(uint8_t flags)
{
    BaseDestructor();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x419900 (thiscall, no arguments; ret 0): the destructor body; the object's vptr becomes the IPileRole vptr */
void CDeliverPileRole::BaseDestructor()
{
    *reinterpret_cast<uintptr_t *>(this) = game::roles::IPileRole::kVtable;
}

}
}
}

CC_THISCALL int S4R_CDeliverPileRole_TypeId(game::roles::piles::CDeliverPileRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDeliverPileRole_Save(game::roles::piles::CDeliverPileRole *self, void *stream)
{
    self->Save(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDeliverPileRole_ReleaseTarget(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile, int unused)
{
    self->ReleaseTarget(pile, unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDeliverPileRole_Attach(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile)
{
    self->Attach(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDeliverPileRole_DeliverStep(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile)
{
    self->DeliverStep(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDeliverPileRole_Stop(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile)
{
    self->Stop(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDeliverPileRole_Restart(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile)
{
    self->Restart(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::piles::CDeliverPileRole *S4R_CDeliverPileRole_ScalarDeleting(game::roles::piles::CDeliverPileRole *self, uint8_t flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDeliverPileRole_BaseDestructor(game::roles::piles::CDeliverPileRole *self)
{
    self->BaseDestructor();
    S4R_NO_TAIL_JUMP();
}

/* 0x419850 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IPileRole::LoadBase (0x41BE40) runs first;
   the unwind action is IPileRole::SetVtableOnly (0x4193D0). */
game::roles::piles::CDeliverPileRole *game::roles::piles::CDeliverPileRole::ConstructForLoad(msvc6::IStream &stream)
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

game::roles::piles::CDeliverPileRole *CC_THISCALL S4R_CDeliverPileRole_ConstructForLoad(game::roles::piles::CDeliverPileRole *self, void *stream)
{
    game::roles::piles::CDeliverPileRole *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

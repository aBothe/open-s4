/* CProductionPileRole.cpp - CProductionPileRole (CProductionPileRole.hpp): 0x41B450 (TypeId), 0x41C170 (Save), 0x41C240
   (CountStatistics), 0x41C1A0 (Attach), 0x41C1D0 (ProduceStep), 0x41C230 (HalveCounter), 0x41B460 (ScalarDeleting), 0x41B480
   (BaseDestructor). Rebuilt: the stream constructor 0x41C0F0 (ConstructForLoad) (it reads the version and throws the game's exception otherwise). */
#include "game/map/TileRecord.hpp"
#include "s4.h"
#include "msvc6.h"
#include "game/roles/piles/CProductionPileRole.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/objects/CPile.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/objects/ObjectBase.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/map/CellObjectList.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/map/Landscape.hpp"

/* game globals */
#define PRODUCTION_VERSION     1                                          /* the version value of the save text (and of the stream constructor) */

/* original functions still called (their stack cleanup as in the disassembly) */

namespace game {
namespace roles {
namespace piles {

namespace {


}

/* 0x41B450 (thiscall, no arguments; ret 0): slot 0, the type id */
int CProductionPileRole::TypeId()
{
    return CProductionPileRole::GlobalTypeId();
}

/* 0x41C170 (thiscall, one argument: the stream; ret 4): slot 1, the save. The interface's save, then " 1 " */
void CProductionPileRole::Save(msvc6::OStream &stream)
{
    S4R_IPileRole_Dump(this, &stream); /* 0x41BE90: IPileRole::Dump */
    stream << (char)(' ') << (unsigned)(PRODUCTION_VERSION) << (char)(' ');
}

/* 0x41C240 (thiscall, two arguments: the pile, the count; ret 8): slot 2. The family base first; with a positive count the
   statistics of the pile's cell are added: the kind of the cell's object (record low nibble), the pile's slot 15 value and the count. */
void CProductionPileRole::CountStatistics(game::simulation::CPile *pile, int count)
{
    game::roles::IPileRole::FamilyListStep(pile, count);
    if (count > 0) {
        unsigned cell = S4R_ObjectBase_CellIndex(reinterpret_cast<game::simulation::ObjectBase *>(pile));
        unsigned id = game::map::Landscape::Get().TerritoryIndex()[cell];
        unsigned owner = ::game::map::TileRecord::At(id).OwningPlayer();
        int value = static_cast<int>(pile->CallSlot15());
        game::statistics::CStatistic::Instance().AddToSlot(owner, value, count);
    }
}

/* 0x41C1A0 (thiscall, one argument: the pile; ret 4): slot 9, the attach of the production role */
void CProductionPileRole::Attach(game::simulation::CPile *pile)
{
    IPileRole::Attach(pile);
    pile->roleType = game::simulation::PileRoleType::Production;
    pile->flag50 = 1;
    S4R_AddToCellList(pile, static_cast<uint32_t>(-1), 0);
    pile->RegisterForLogicUpdate(0x1F);
}

/* 0x41C1D0 (thiscall, one argument: the pile; ret 4): slot 10, the produce step. When the amount byte (+0x45) minus the byte at
   +0x46 is at least 2, the cell's record target gets the pile through 0x49D980. The pile's task is then set to 0x1F. */
void CProductionPileRole::ProduceStep(game::simulation::CPile *pile)
{
    int spare = pile->amountByte - pile->claimedItemCount;
    if (spare >= 2) {
        unsigned cell = S4R_ObjectBase_CellIndex(reinterpret_cast<game::simulation::ObjectBase *>(pile));
        unsigned id = game::map::Landscape::Get().TileIds()[cell];
        game::ecosector::CEcoSector *target = static_cast<game::ecosector::CEcoSector *>(PileTargetOf(PileTargetIndex(id)));
        target->ProducePile(pile);
    }
    pile->RegisterForLogicUpdate(0x1F);
}

/* 0x41C230 (thiscall, two arguments: an unused int, the pointer; ret 8): slot 11. The int is halved (C division: the original's
   cdq / sub / sar gives the same result as / 2 for a signed int). */
void CProductionPileRole::HalveCounter(int unused, int *counter)
{
    (void)unused;
    *counter /= 2;
}

/* 0x41B460 (thiscall, one argument: the flags; ret 4): slot 19, the scalar deleting destructor */
CProductionPileRole *CProductionPileRole::ScalarDeleting(uint8_t flags)
{
    BaseDestructor();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x41B480 (thiscall, no arguments; ret 0): the body of the destructor; the object's vptr becomes the IPileRole vptr */
void CProductionPileRole::BaseDestructor()
{
    *reinterpret_cast<uintptr_t *>(this) = game::roles::IPileRole::kVtable;
}

}
}
}

CC_THISCALL int S4R_CProductionPileRole_TypeId(game::roles::piles::CProductionPileRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CProductionPileRole_Save(game::roles::piles::CProductionPileRole *self, void *stream)
{
    self->Save(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CProductionPileRole_CountStatistics(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile, int count)
{
    self->CountStatistics(pile, count);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CProductionPileRole_Attach(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile)
{
    self->Attach(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CProductionPileRole_ProduceStep(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile)
{
    self->ProduceStep(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CProductionPileRole_HalveCounter(game::roles::piles::CProductionPileRole *self, int unused, int *counter)
{
    (void)self;
    game::roles::piles::CProductionPileRole::HalveCounter(unused, counter);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::piles::CProductionPileRole *S4R_CProductionPileRole_ScalarDeleting(game::roles::piles::CProductionPileRole *self, uint8_t flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CProductionPileRole_BaseDestructor(game::roles::piles::CProductionPileRole *self)
{
    self->BaseDestructor();
    S4R_NO_TAIL_JUMP();
}

/* 0x41C0F0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IPileRole::LoadBase (0x41BE40) runs first;
   the unwind action is IPileRole::SetVtableOnly (0x4193D0). */
game::roles::piles::CProductionPileRole *game::roles::piles::CProductionPileRole::ConstructForLoad(msvc6::IStream &stream)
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

game::roles::piles::CProductionPileRole *CC_THISCALL S4R_CProductionPileRole_ConstructForLoad(game::roles::piles::CProductionPileRole *self, void *stream)
{
    game::roles::piles::CProductionPileRole *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

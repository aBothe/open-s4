/* CProductionPileRole.cpp - CProductionPileRole (CProductionPileRole.hpp): 0x41B450 (TypeId), 0x41C170 (Dump, the save), 0x41C240 (slot 2,
   CountStatistics), 0x41C1A0 (slot 9, Attach), 0x41C1D0 (slot 10, ProduceStep), 0x41C230 (slot 11, HalveCounter), 0x41B460 (slot 19, the
   destructor), 0x41C0F0 (the load constructor). */
#include "game/map/TileRecord.hpp"
#include "msvc6_heap.h"
#include "msvc6.h"
#include "game/roles/piles/CProductionPileRole.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/objects/CPile.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/objects/ObjectBase.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/map/CellObjectList.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/map/Landscape.hpp"

/* game globals */
#define PRODUCTION_VERSION     1                                          /* the version value of the save text (and of the stream constructor) */

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace piles {

/* 0x41B450 (thiscall, no arguments; ret 0): slot 0, the type id */
int CProductionPileRole::TypeId()
{
    return CProductionPileRole::GlobalTypeId();
}

/* 0x41C170 (thiscall, one argument: the stream; ret 4; slot 1): the save. The interface's dump, then " 1 " */
void CProductionPileRole::Dump(io::stream::TextWriter &stream)
{
    IPileRole::Dump(stream); /* 0x41BE90: the base dump */
    stream << (char)(' ') << (unsigned)(PRODUCTION_VERSION) << (char)(' ');
}

/* 0x41C240 (thiscall, two arguments: the pile, the count; ret 8): slot 2. The family base first; with a positive count the
   statistics of the pile's cell are added: the kind of the cell's object (record low nibble), the pile's slot 15 value and the count. */
void CProductionPileRole::Slot2(game::simulation::CPile *pile, uint32_t countValue)
{
    IPileRole::Slot2(pile, countValue);
    const int32_t count = static_cast<int32_t>(countValue);
    if (count > 0) {
        unsigned cell = S4R_ObjectBase_CellIndex(reinterpret_cast<game::simulation::ObjectBase *>(pile));
        unsigned id = game::map::Landscape::Get().TerritoryIndex()[cell];
        unsigned owner = ::game::map::TileRecord::At(id).OwningPlayer();
        int value = static_cast<int>(pile->CallSlot15());
        game::statistics::CStatistic::Instance().AddToSlot(owner, value, count);
    }
}

/* 0x41C1A0 (thiscall, one argument: the pile; ret 4): slot 9, the attach of the production role. Returns the pile. */
uint32_t CProductionPileRole::Attach(game::simulation::CPile *pile)
{
    pile->roleType = game::simulation::PileRoleType::Production;
    pile->flag50 = 1;
    S4R_AddToCellList(pile, static_cast<uint32_t>(-1), 0);
    pile->RegisterForLogicUpdate(0x1F);
    return IPileRole::Attach(pile); /* 0x41BFB0: the interface attach (no work; its result is the pile) */
}

/* 0x41C1D0 (thiscall, one argument: the pile; ret 4): slot 10, the produce step. When the amount byte (+0x45) minus the byte at
   +0x46 is at least 2, the cell's record target gets the pile through 0x49D980. The pile's task is then set to 0x1F. */
void CProductionPileRole::Slot10(game::simulation::CPile *pile)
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

/* 0x41C230 (thiscall, two arguments: the pile, the pointer; ret 8): slot 11. The int is halved (C division: the original's
   cdq / sub / sar gives the same result as / 2 for a signed int). The pile is not read. */
void CProductionPileRole::Slot11(game::simulation::CPile *pile, int32_t *counter)
{
    (void)pile;
    *counter /= 2;
}

/* 0x41C0F0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IPileRole::LoadBase (0x41BE40) runs first,
   then the version (an unsigned int, must be 1; else the invalid-map exception). */
CProductionPileRole *CProductionPileRole::ConstructForLoad(io::stream::TextReader &stream)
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

CC_THISCALL int S4R_CProductionPileRole_TypeId(game::roles::piles::CProductionPileRole *self)
{
    auto result = self->game::roles::piles::CProductionPileRole::TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CProductionPileRole_Save(game::roles::piles::CProductionPileRole *self, void *stream)
{
    self->game::roles::piles::CProductionPileRole::Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CProductionPileRole_CountStatistics(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile, int count)
{
    self->game::roles::piles::CProductionPileRole::Slot2(pile, static_cast<uint32_t>(count));
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CProductionPileRole_Attach(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile)
{
    auto result = self->game::roles::piles::CProductionPileRole::Attach(pile);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CProductionPileRole_ProduceStep(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile)
{
    self->game::roles::piles::CProductionPileRole::Slot10(pile);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CProductionPileRole_HalveCounter(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile, int32_t *counter)
{
    self->game::roles::piles::CProductionPileRole::Slot11(pile, counter);
    S4R_NO_TAIL_JUMP();
}

/* 0x41B460 (thiscall, one argument: the flags; ret 4; returns this): the scalar deleting destructor. The destructor body is the compiler's
   (no fields); bit 0 of the flags frees the block through the game's operator delete. */
CC_THISCALL game::roles::piles::CProductionPileRole *S4R_CProductionPileRole_ScalarDeleting(game::roles::piles::CProductionPileRole *self, uint8_t flags)
{
    self->game::roles::piles::CProductionPileRole::~CProductionPileRole();
    if ((flags & 1) != 0)
        game_delete(self);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL game::roles::piles::CProductionPileRole *S4R_CProductionPileRole_ConstructForLoad(game::roles::piles::CProductionPileRole *self, void *stream)
{
    /* the object is constructed in place (the vptr is the compiler's), then the load runs on it */
    game::roles::piles::CProductionPileRole *result = new (self) game::roles::piles::CProductionPileRole();
    result->ConstructForLoad(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

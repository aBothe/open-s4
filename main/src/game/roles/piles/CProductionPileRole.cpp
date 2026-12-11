/* CProductionPileRole.cpp - CProductionPileRole (CProductionPileRole.hpp): 0x41B450 (TypeId), 0x41C170 (Save), 0x41C240
   (CountStatistics), 0x41C1A0 (Attach), 0x41C1D0 (ProduceStep), 0x41C230 (HalveCounter), 0x41B460 (ScalarDeleting), 0x41B480
   (BaseDestructor). Not rebuilt: the stream constructor 0x41C0F0 (it reads the version and throws the game's exception otherwise). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/piles/CProductionPileRole.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/CPile.hpp"
#include "game/ObjectBase.hpp"
#include "msvc6_stream.h"
#include "game/roles/RoleConstants.hpp"

/* game globals */
#define PRODUCTION_TYPE_ID     GAME_VAR(int, 0x00627AD0)                  /* the role's type id (slot 0) */
#define PRODUCTION_STAT_CELLS  GAME_VAR(uint16_t *, 0x009A4124)           /* the object id of each map cell, for the statistics */
#define PRODUCTION_STATS       ((void *)0x00795938)                       /* the statistics object of CountStatistics */
#define PRODUCTION_VERSION     1                                          /* the version value of the save text (and of the stream constructor) */

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_FAMILY_STEP       ((void (CC_THISCALL *)(void *, void *, int))0x0041BF50)    /* IPileRole's slot 2, the family base (ret 8) */
#define ORIG_CELL_INDEX        ((unsigned (CC_THISCALL *)(void *))0x00472930)             /* the pile's cell index (thiscall; ret 0) */
#define ORIG_STAT_ADD          ((void (CC_THISCALL *)(void *, unsigned, int, int))0x004B8F80) /* the statistics add (thiscall, three args; ret 0xC) */
#define ORIG_PRODUCE_TARGET    ((void (CC_THISCALL *)(void *, void *))0x0049D980)         /* the target object's produce (thiscall; ret 4) */

namespace game {
namespace roles {
namespace piles {

namespace {


}

/* 0x41B450 (thiscall, no arguments; ret 0): slot 0, the type id */
int CProductionPileRole::TypeId()
{
    return PRODUCTION_TYPE_ID;
}

/* 0x41C170 (thiscall, one argument: the stream; ret 4): slot 1, the save. The interface's save, then " 1 " */
void CProductionPileRole::Save(msvc6::OStream *stream)
{
    ORIG_41BE90(this, stream);
    msvc6::OStream *out = &(*stream << (char)(' '));
    out = &(*out << (unsigned)(PRODUCTION_VERSION));
    *out << (char)(' ');
}

/* 0x41C240 (thiscall, two arguments: the pile, the count; ret 8): slot 2. The family base first; with a positive count the
   statistics of the pile's cell are added: the kind of the cell's object (record low nibble), the pile's slot 15 value and the count. */
void CProductionPileRole::CountStatistics(game::simulation::CPile *pile, int count)
{
    ORIG_FAMILY_STEP(this, pile, count);
    if (count > 0) {
        unsigned cell = ORIG_CELL_INDEX(pile);
        unsigned id = PRODUCTION_STAT_CELLS[cell];
        unsigned kind = *reinterpret_cast<uint32_t *>(PILE_RECORDS + id * 20) & 0xF;
        int value = ((int (CC_THISCALL *)(void *))VFUNC(pile, 15))(pile);
        ORIG_STAT_ADD(PRODUCTION_STATS, kind, value, count);
    }
}

/* 0x41C1A0 (thiscall, one argument: the pile; ret 4): slot 9, the attach of the production role */
void CProductionPileRole::Attach(game::simulation::CPile *pile)
{
    IPileRole::Attach(pile);
    pile->roleType = 0;
    pile->flag50 = 1;
    ORIG_41A690(pile, -1, 0);
    pile->SetTaskByManager(0x1F);
}

/* 0x41C1D0 (thiscall, one argument: the pile; ret 4): slot 10, the produce step. When the amount byte (+0x45) minus the byte at
   +0x46 is at least 2, the cell's record target gets the pile through 0x49D980. The pile's task is then set to 0x1F. */
void CProductionPileRole::ProduceStep(game::simulation::CPile *pile)
{
    int spare = pile->amountByte - pile->byte46;
    if (spare >= 2) {
        unsigned cell = ORIG_CELL_INDEX(pile);
        unsigned id = PILE_CELL_IDS[cell];
        void *target = PileTargetOf(PileTargetIndex(id));
        ORIG_PRODUCE_TARGET(target, pile);
    }
    pile->SetTaskByManager(0x1F);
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
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CProductionPileRole_Save(game::roles::piles::CProductionPileRole *self, void *stream)
{
    self->Save((msvc6::OStream *)stream);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CProductionPileRole_CountStatistics(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile, int count)
{
    self->CountStatistics(pile, count);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CProductionPileRole_Attach(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile)
{
    self->Attach(pile);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CProductionPileRole_ProduceStep(game::roles::piles::CProductionPileRole *self, game::simulation::CPile *pile)
{
    self->ProduceStep(pile);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CProductionPileRole_HalveCounter(game::roles::piles::CProductionPileRole *self, int unused, int *counter)
{
    (void)self;
    game::roles::piles::CProductionPileRole::HalveCounter(unused, counter);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL game::roles::piles::CProductionPileRole *S4R_CProductionPileRole_ScalarDeleting(game::roles::piles::CProductionPileRole *self, uint8_t flags)
{
    auto result = self->ScalarDeleting(flags);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CProductionPileRole_BaseDestructor(game::roles::piles::CProductionPileRole *self)
{
    self->BaseDestructor();
    __asm__ __volatile__("" ::: "memory");
}

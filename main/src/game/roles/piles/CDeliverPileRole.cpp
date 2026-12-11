/* CDeliverPileRole.cpp - CDeliverPileRole (CDeliverPileRole.hpp): 0x4198D0 (TypeId), 0x419910 (Save), 0x419A20 (ReleaseTarget),
   0x419940 (Attach), 0x4199B0 (DeliverStep), 0x419960 (Stop), 0x419980 (Restart), 0x4198E0 (ScalarDeleting), 0x419900 (BaseDestructor).
   Not rebuilt: the stream constructor 0x419850 (it reads the version and throws the game's exception otherwise). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/piles/CDeliverPileRole.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/CPile.hpp"
#include "game/ObjectBase.hpp"
#include "game/SaveStream.hpp"
#include "game/roles/RoleConstants.hpp"

/* game globals */
#define DELIVER_TYPE_ID        GAME_VAR(int, 0x0062772C)                  /* the role's type id (slot 0) */
#define DELIVER_CELL_IDS       GAME_VAR(uint16_t *, 0x00681DFC)           /* the object id of each map cell (index = cell) */
#define DELIVER_RECORDS        0x009040F8                                 /* 20-byte records by object id: +0 the kind (low
                                                                              nibble), +4 the high word = index into DELIVER_TARGETS */
#define DELIVER_TARGETS        ((void **)0x007798A4)                      /* the table of the objects the records point to */
#define DELIVER_VERSION        1                                          /* the version value of the save text (and of the stream constructor) */

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_BASE_SAVE         ((void (CC_THISCALL *)(void *, void *))0x0041BE90)         /* IPileRole's save (thiscall, the stream; ret 4) */
#define ORIG_CELL_INDEX        ((unsigned (CC_THISCALL *)(void *))0x00472930)             /* the pile's cell index (thiscall; ret 0) */
#define ORIG_PILE_CLEANUP      ((void (CC_THISCALL *)(void *))0x0041A790)                 /* the pile's cleanup (thiscall; ret 0) */
#define ORIG_PILE_SETUP        ((void (CC_THISCALL *)(void *, int, int))0x0041A690)       /* the pile's step (thiscall, two args; ret 8) */
#define ORIG_PILE_RESET        ((void (CC_THISCALL *)(void *, int))0x0041AA50)            /* the pile's reset (thiscall, one arg; ret 4) */
#define ORIG_TARGET_DELIVER    ((void (CC_THISCALL *)(void *, unsigned, int))0x0049C6E0)  /* the target object's deliver (thiscall; ret 8) */
#define ORIG_BUILDING_RELEASE  ((void (CC_THISCALL *)(void *, int))0x00420300)            /* the building's release (thiscall, one arg; ret 4) */
#define ORIG_IPILE_VTABLE      0x005C3708                                                 /* IPileRole's vptr, stored by the body */

namespace game {
namespace roles {
namespace piles {

namespace {

/* the record of an object id (20 bytes): the index into DELIVER_TARGETS is the high word of its +4 */
unsigned TargetIndexOf(unsigned id)
{
    return *reinterpret_cast<uint32_t *>(DELIVER_RECORDS + 4 + id * 20) >> 16;
}

/* the object of a target index */
void *TargetOf(unsigned index)
{
    return DELIVER_TARGETS[index];
}

}

/* 0x4198D0 (thiscall, no arguments; ret 0): slot 0, the type id */
int CDeliverPileRole::TypeId()
{
    return DELIVER_TYPE_ID;
}

/* 0x419910 (thiscall, one argument: the stream; ret 4): slot 1, the save. The interface's save, then " 1 " */
void CDeliverPileRole::Save(void *stream)
{
    ORIG_BASE_SAVE(this, stream);
    void *out = SAVE_CHAR(stream, ' ');
    out = SAVE_UINT(out, DELIVER_VERSION);
    SAVE_CHAR(out, ' ');
}

/* 0x419A20 (thiscall, two arguments: the pile, an unused int; ret 8): slot 2. The pile's target object (word +0x52) is released
   through the building's method, when it is a building (kind 8). The role itself is not read. */
void CDeliverPileRole::ReleaseTarget(game::simulation::CPile *pile, int unused)
{
    (void)unused;
    unsigned id = pile->word52;
    game::simulation::ObjectBase *building = ROLE_OBJECT_TABLE[id];
    if (building != nullptr && building->kind == game::simulation::ObjectKind::Building) {
        int value = ((int (CC_THISCALL *)(void *))VFUNC(pile, 15))(pile);
        ORIG_BUILDING_RELEASE(building, value);
    }
}

/* 0x419940 (thiscall, one argument: the pile; ret 4): slot 9, the attach of the deliver role */
void CDeliverPileRole::Attach(game::simulation::CPile *pile)
{
    IPileRole::Attach(pile);
    pile->roleType = 1;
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
    if (pile->byte47 + pile->amountByte < 8) {
        unsigned cell = ORIG_CELL_INDEX(pile);
        unsigned id = DELIVER_CELL_IDS[cell];
        unsigned index = TargetIndexOf(id);
        if (index == 0)
            return;
        void *target = TargetOf(index);
        unsigned word52 = pile->word52;
        int value = ((int (CC_THISCALL *)(void *))VFUNC(pile, 15))(pile);
        ORIG_TARGET_DELIVER(target, word52, value);
    }
    pile->SetTaskByManager(0x1F);
}

/* 0x419960 (thiscall, one argument: the pile; ret 4): slot 16. The pile's cleanup, the flag at +0x50 is set, then the pile's
   step with (-1, 0). */
void CDeliverPileRole::Stop(game::simulation::CPile *pile)
{
    ORIG_PILE_CLEANUP(pile);
    pile->flag50 = 1;
    ORIG_PILE_SETUP(pile, -1, 0);
}

/* 0x419980 (thiscall, one argument: the pile; ret 4): slot 17. The pile's cleanup, the reset with 0, the flag at +0x50 is
   cleared and the pile's task is set to 0x1F. */
void CDeliverPileRole::Restart(game::simulation::CPile *pile)
{
    ORIG_PILE_CLEANUP(pile);
    ORIG_PILE_RESET(pile, 0);
    pile->flag50 = 0;
    pile->SetTaskByManager(0x1F);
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
    *reinterpret_cast<uintptr_t *>(this) = ORIG_IPILE_VTABLE;
}

}
}
}

CC_THISCALL int S4R_CDeliverPileRole_TypeId(game::roles::piles::CDeliverPileRole *self)
{
    auto result = self->TypeId();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CDeliverPileRole_Save(game::roles::piles::CDeliverPileRole *self, void *stream)
{
    self->Save(stream);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CDeliverPileRole_ReleaseTarget(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile, int unused)
{
    self->ReleaseTarget(pile, unused);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CDeliverPileRole_Attach(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile)
{
    self->Attach(pile);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CDeliverPileRole_DeliverStep(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile)
{
    self->DeliverStep(pile);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CDeliverPileRole_Stop(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile)
{
    self->Stop(pile);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CDeliverPileRole_Restart(game::roles::piles::CDeliverPileRole *self, game::simulation::CPile *pile)
{
    self->Restart(pile);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL game::roles::piles::CDeliverPileRole *S4R_CDeliverPileRole_ScalarDeleting(game::roles::piles::CDeliverPileRole *self, uint8_t flags)
{
    auto result = self->ScalarDeleting(flags);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CDeliverPileRole_BaseDestructor(game::roles::piles::CDeliverPileRole *self)
{
    self->BaseDestructor();
    __asm__ __volatile__("" ::: "memory");
}

/* game/roles/piles/CBuildingSitePileRole.cpp - CBuildingSitePileRole (CBuildingSitePileRole.hpp): 0x4196D0 (TypeId), 0x4197A0
   (slot 2), 0x419740 (slot 9, Attach), 0x419760 (slot 16), 0x419780 (slot 17), 0x4196E0 (slot 19, the scalar deleting destructor).
   Not rebuilt yet (original code): the save (slot 1, 0x419710).
   The object table 0x738A4C, the pile helpers 0x41A690, 0x41A790 and 0x41AA50 and the original 0x420300 are the original's. */
#include "s4.h"
#include "game/roles/piles/CBuildingSitePileRole.hpp"
#include "game/CPile.hpp"
#include "game/ObjectBase.hpp"

/* the game's values and original functions still called (their stack cleanup as in the disassembly) */
#define BUILDINGSITE_TYPE_ID GAME_VAR(int, 0x00627700)   /* the role's type id (slot 0) */
#define OBJECT_TABLE         ((void **)0x00738A4C)       /* the object table by id (see CObjectView.cpp) */
#define PILEROLE_DELETE_FLAG 0x01                        /* bit 0 of the scalar deleting destructor: free the block */

#define ORIG_5AFEF6   ((void (CC_CDECL *)(void *))0x005AFEF6)                        /* ret 0: operator delete wrapper */
#define ORIG_41A790(p)        ((void (CC_THISCALL *)(void *))0x0041A790)(p)          /* ret 0 */
#define ORIG_41AA50(p, a)     ((void (CC_THISCALL *)(void *, int))0x0041AA50)(p, a)  /* ret 4 */
#define ORIG_41A690(p, a, b)  ((void (CC_THISCALL *)(void *, int, int))0x0041A690)(p, a, b) /* ret 8 */
#define ORIG_420300(p, a)     ((void (CC_THISCALL *)(void *, unsigned))0x00420300)(p, a)    /* ret 4 */

/* the pile's virtual slot 15 is ObjectBase::ReturnZero15 (0x40D6F0, ret 0) */
#define PILE_VT_RETURNZERO15(p) ((unsigned (CC_THISCALL *)(void *))VFUNC(p, 15))(p)

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

namespace game {
namespace roles {
namespace piles {

/* 0x4196D0 (thiscall, no arguments; ret 0) */
int CBuildingSitePileRole::TypeId()
{
    return BUILDINGSITE_TYPE_ID;
}

/* 0x4197A0 (thiscall, one argument: the pile, read from the stack; ret 8; the second argument is not read) */
void CBuildingSitePileRole::Slot2(game::simulation::CPile *pile, void *unused)
{
    (void)unused;
    void *entry = OBJECT_TABLE[pile->word52];
    unsigned value = PILE_VT_RETURNZERO15(pile);
    ORIG_420300(entry, value);
}

/* 0x419740 (thiscall, one argument: the pile; ret 4): the interface attach, then the pile's role type and flag */
void CBuildingSitePileRole::Attach(game::simulation::CPile *pile)
{
    IPileRole::Attach(pile);                /* 0x41BFB0 */
    pile->roleType = 5;                     /* +0x48 of the pile */
    pile->flag50 = 0;
}

/* 0x419760 (thiscall, one argument: the pile; ret 4) */
void CBuildingSitePileRole::Slot16(game::simulation::CPile *pile)
{
    ORIG_41A790(pile);
    pile->flag50 = 1;
    ORIG_41A690(pile, -1, 0);
}

/* 0x419780 (thiscall, one argument: the pile; ret 4) */
void CBuildingSitePileRole::Slot17(game::simulation::CPile *pile)
{
    ORIG_41A790(pile);
    ORIG_41AA50(pile, 0);
    pile->flag50 = 0;
}

/* 0x4196E0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor (see CAnyWherePileRole.cpp) */
CBuildingSitePileRole *CBuildingSitePileRole::ScalarDeleting(uint8_t flags)
{
    *reinterpret_cast<uintptr_t *>(this) = IPileRole::kVtable;
    if ((flags & PILEROLE_DELETE_FLAG) != 0)
        ORIG_5AFEF6(this);
    return this;
}

}
}
}

CC_THISCALL int S4R_CBuildingSitePileRole_TypeId(game::roles::piles::CBuildingSitePileRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CBuildingSitePileRole_Slot2(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile, void *unused)
{
    self->Slot2(pile, unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSitePileRole_Attach(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile)
{
    self->Attach(pile);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSitePileRole_Slot16(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile)
{
    self->Slot16(pile);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CBuildingSitePileRole_Slot17(game::roles::piles::CBuildingSitePileRole *self, game::simulation::CPile *pile)
{
    self->Slot17(pile);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::piles::CBuildingSitePileRole *S4R_CBuildingSitePileRole_ScalarDeleting(game::roles::piles::CBuildingSitePileRole *self, uint8_t flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

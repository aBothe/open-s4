/* game/roles/piles/CAnyWherePileRole.cpp - CAnyWherePileRole (CAnyWherePileRole.hpp): 0x419460 (TypeId), 0x419550 (slot 4),
   0x4194D0 (slot 9, Attach), 0x419530 (slot 10), 0x419570 (slot 12), 0x419590 (slot 13), 0x419430 / 0x419440 / 0x419450
   (slots 15 to 17), 0x4195B0 (slot 18), 0x419470 (slot 19, the scalar deleting destructor).
   Not rebuilt yet (original code): the save (slot 1, 0x4194A0) and the load constructor (0x419320).
   The pool lookup 0x41B5E0 and the pile helpers 0x41A690, 0x41AA00, 0x41AA50 and the trade role's 0x41C050 are the original's. */
#include "s4.h"
#include "game/roles/piles/CAnyWherePileRole.hpp"
#include "game/CPile.hpp"
#include "game/ObjectBase.hpp"

/* the game's values and original functions still called (their stack cleanup as in the disassembly) */
#define ANYWHERE_TYPE_ID     GAME_VAR(int, 0x006276C4)   /* the role's type id (slot 0) */
#define ANYWHERE_POOL        ((void *)0x0068CF60)        /* the pile pool (the object of 0x41B5E0, see CPile.hpp) */
#define PILEROLE_DELETE_FLAG 0x01                        /* bit 0 of the scalar deleting destructor: free the block */
#define PILE_TASK_ANYWHERE   0x1F                        /* the SetTaskByManager argument of the any-where role */

#define ORIG_5AFEF6   ((void (CC_CDECL *)(void *))0x005AFEF6)                       /* ret 0: operator delete wrapper */
#define ORIG_41AA00(p)        ((void (CC_THISCALL *)(void *))0x00041AA00)(p)        /* ret 0 */
#define ORIG_41AA50(p, a)     ((void (CC_THISCALL *)(void *, int))0x0041AA50)(p, a) /* ret 4 */
#define ORIG_41A690(p, a, b)  ((void (CC_THISCALL *)(void *, int, int))0x0041A690)(p, a, b) /* ret 8 */
#define ORIG_41B5E0(p, a)     ((uint32_t (CC_THISCALL *)(void *, unsigned))0x0041B5E0)(p, a) /* ret 4 */
#define ORIG_41C050(p, a, b)  ((uint32_t (CC_THISCALL *)(void *, void *, void *))0x0041C050)(p, a, b) /* ret 8 */

/* the pile's virtual slots: 10 is ObjectBase::GetByte21 (0x472A60, ret 0); slot 26 (vtable offset 0x68) is not named yet */
#define PILE_VT_GETBYTE21(p)  ((unsigned (CC_THISCALL *)(void *))VFUNC(p, 10))(p)
#define PILE_VT_SLOT26(p)     ((void (CC_THISCALL *)(void *))VFUNC(p, 26))(p)

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

namespace game {
namespace roles {
namespace piles {

/* 0x419460 (thiscall, no arguments; ret 0) */
int CAnyWherePileRole::TypeId()
{
    return ANYWHERE_TYPE_ID;
}

/* 0x419550 (thiscall, one argument: the object, read from the stack; ret 4): the pool lookup of the object's id (+0x08) */
uint32_t CAnyWherePileRole::Slot4Lookup(game::simulation::ObjectBase *obj)
{
    return ORIG_41B5E0(ANYWHERE_POOL, obj->id);
}

/* 0x4194D0 (thiscall, one argument: the pile; ret 4): the attach of an any-where role (slot 9) */
void CAnyWherePileRole::Attach(game::simulation::CPile *pile)
{
    IPileRole::Attach(pile);                /* 0x41BFB0, the interface attach */
    PILE_VT_SLOT26(pile);                   /* the pile's slot 26; the result is not used */
    pile->field14 |= 0x100;                 /* or dh, 1: bit 8 of the pile's dword at +0x14 */
    pile->roleType = 3;                     /* +0x48 of the pile: the role type of an any-where pile */
    pile->flag50 = 1;
    if (PILE_VT_GETBYTE21(pile) != 0) {
        ORIG_41A690(pile, -1, 0);
        pile->SetTaskByManager(PILE_TASK_ANYWHERE);
    } else {
        /* the pool lookup of this role's word at +0x04 (the result is not used) */
        ORIG_41B5E0(ANYWHERE_POOL, savedWord);
    }
}

/* 0x419530 (thiscall, one argument: the pile; ret 4): virtual slot 10 */
void CAnyWherePileRole::Slot10(game::simulation::CPile *pile)
{
    ORIG_41AA00(pile);
    pile->SetTaskByManager(PILE_TASK_ANYWHERE);
}

/* 0x419570 (thiscall, two arguments: the pile, the value; ret 8): virtual slot 12 */
void CAnyWherePileRole::Slot12(game::simulation::CPile *pile, int value)
{
    ORIG_41A690(pile, -1, value);
}

/* 0x419590 (thiscall, two arguments: the pile, the value; ret 8): virtual slot 13, returns false */
uint8_t CAnyWherePileRole::Slot13(game::simulation::CPile *pile, int value)
{
    ORIG_41AA50(pile, value);
    return 0;
}

/* 0x419430 (thiscall, two arguments; ret 8): virtual slot 15, no work */
void CAnyWherePileRole::Slot15(void *a, void *b)
{
    (void)a;
    (void)b;
}

/* 0x419440 (thiscall, one argument; ret 4): virtual slot 16, no work */
void CAnyWherePileRole::Slot16(void *a)
{
    (void)a;
}

/* 0x419450 (thiscall, one argument; ret 4): virtual slot 17, no work */
void CAnyWherePileRole::Slot17(void *a)
{
    (void)a;
}

/* 0x4195B0 (thiscall, two arguments; ret 8): virtual slot 18, forwards to 0x41C050 */
uint32_t CAnyWherePileRole::Slot18(void *a, void *b)
{
    return ORIG_41C050(this, a, b);
}

/* 0x419470 (thiscall, one argument: the flags; ret 4): virtual slot 19, the scalar deleting destructor. The vtable is the
   interface's (as the base constructor 0x419490 stores it), then the block is freed with bit 0 of the flags. */
CAnyWherePileRole *CAnyWherePileRole::ScalarDeleting(uint8_t flags)
{
    *reinterpret_cast<uintptr_t *>(this) = IPileRole::kVtable;
    if ((flags & PILEROLE_DELETE_FLAG) != 0)
        ORIG_5AFEF6(this);
    return this;
}

}
}
}

CC_THISCALL int S4R_CAnyWherePileRole_TypeId(game::roles::piles::CAnyWherePileRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CAnyWherePileRole_Slot4Lookup(game::roles::piles::CAnyWherePileRole *self, game::simulation::ObjectBase *obj)
{
    auto result = self->Slot4Lookup(obj);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CAnyWherePileRole_Attach(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile)
{
    self->Attach(pile);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot10(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile)
{
    self->Slot10(pile);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot12(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, int value)
{
    self->Slot12(pile, value);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CAnyWherePileRole_Slot13(game::roles::piles::CAnyWherePileRole *self, game::simulation::CPile *pile, int value)
{
    auto result = self->Slot13(pile, value);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot15(game::roles::piles::CAnyWherePileRole *self, void *a, void *b)
{
    self->Slot15(a, b);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot16(game::roles::piles::CAnyWherePileRole *self, void *a)
{
    self->Slot16(a);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnyWherePileRole_Slot17(game::roles::piles::CAnyWherePileRole *self, void *a)
{
    self->Slot17(a);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CAnyWherePileRole_Slot18(game::roles::piles::CAnyWherePileRole *self, void *a, void *b)
{
    auto result = self->Slot18(a, b);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::piles::CAnyWherePileRole *S4R_CAnyWherePileRole_ScalarDeleting(game::roles::piles::CAnyWherePileRole *self, uint8_t flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

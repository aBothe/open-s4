/* CStoragePileRole.cpp - CStoragePileRole (CStoragePileRole.hpp): 0x41B490 (TypeId), 0x41C3A0 (Save), 0x41C3D0 (Attach),
   0x41B4A0 (ScalarDeleting), 0x41B4C0 (BaseDestructor). Not rebuilt: the stream constructor 0x41C320 (it reads the version and
   throws the game's exception otherwise). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/piles/CStoragePileRole.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/CPile.hpp"
#include "game/SaveStream.hpp"

/* game globals */
#define STORAGE_TYPE_ID        GAME_VAR(int, 0x00627AD4)                  /* the role's type id (slot 0) */
#define STORAGE_VERSION        1                                          /* the version value of the save text (and of the stream constructor) */

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_BASE_SAVE         ((void (CC_THISCALL *)(void *, void *))0x0041BE90)         /* IPileRole's save (thiscall, the stream; ret 4) */
#define ORIG_PILE_STEP         ((void (CC_THISCALL *)(void *, int, int))0x0041A690)       /* the pile's step (thiscall, two args; ret 8) */
#define ORIG_IPILE_VTABLE      0x005C3708                                                 /* IPileRole's vptr, stored by the body */

namespace game {
namespace roles {
namespace piles {

/* 0x41B490 (thiscall, no arguments; ret 0): slot 0, the type id */
int CStoragePileRole::TypeId()
{
    return STORAGE_TYPE_ID;
}

/* 0x41C3A0 (thiscall, one argument: the stream; ret 4): slot 1, the save. The interface's save, then " 1 " */
void CStoragePileRole::Save(void *stream)
{
    ORIG_BASE_SAVE(this, stream);
    void *out = SAVE_CHAR(stream, ' ');
    out = SAVE_UINT(out, STORAGE_VERSION);
    SAVE_CHAR(out, ' ');
}

/* 0x41C3D0 (thiscall, one argument: the pile; ret 4): slot 9, the attach of the storage role */
void CStoragePileRole::Attach(game::simulation::CPile *pile)
{
    IPileRole::Attach(pile);
    pile->roleType = 2;
    pile->flag50 = 1;
    ORIG_PILE_STEP(pile, -1, 0);
}

/* 0x41B4A0 (thiscall, one argument: the flags; ret 4): slot 19, the scalar deleting destructor */
CStoragePileRole *CStoragePileRole::ScalarDeleting(uint8_t flags)
{
    BaseDestructor();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x41B4C0 (thiscall, no arguments; ret 0): the body of the destructor; the object's vptr becomes the IPileRole vptr */
void CStoragePileRole::BaseDestructor()
{
    *reinterpret_cast<uintptr_t *>(this) = ORIG_IPILE_VTABLE;
}

}
}
}

CC_THISCALL int S4R_CStoragePileRole_TypeId(game::roles::piles::CStoragePileRole *self)
{
    auto result = self->TypeId();
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CStoragePileRole_Save(game::roles::piles::CStoragePileRole *self, void *stream)
{
    self->Save(stream);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL void S4R_CStoragePileRole_Attach(game::roles::piles::CStoragePileRole *self, game::simulation::CPile *pile)
{
    self->Attach(pile);
    __asm__ __volatile__("" ::: "memory");
}

CC_THISCALL game::roles::piles::CStoragePileRole *S4R_CStoragePileRole_ScalarDeleting(game::roles::piles::CStoragePileRole *self, uint8_t flags)
{
    auto result = self->ScalarDeleting(flags);
    __asm__ __volatile__("" ::: "memory");
    return result;
}

CC_THISCALL void S4R_CStoragePileRole_BaseDestructor(game::roles::piles::CStoragePileRole *self)
{
    self->BaseDestructor();
    __asm__ __volatile__("" ::: "memory");
}

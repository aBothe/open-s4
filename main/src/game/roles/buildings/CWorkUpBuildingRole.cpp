/* CWorkUpBuildingRole.cpp - CWorkUpBuildingRole (CWorkUpBuildingRole.hpp): 0x425610 (TypeId), 0x425620 (ScalarDeleting), 0x41CF40
   (DestroyBody), 0x425600 (Kind), 0x444030 (SetTableEntry), 0x41CF20 and 0x4449D0 (ReturnTrue, ReturnTrue11), 0x444340 (NoOp),
   0x41CF30 (NoOp23), 0x444730 and 0x4446A0 (FindIdWithValue), 0x444970 (SetFlag10ForAll).
   Not rebuilt (original code): the debug dump 0x443F40, slot 3 0x444350, slot 5 0x444500, slot 6 0x444070, slot 19 0x4441F0,
   slot 22 0x444790 (see the header). */
#include "s4.h"
#include "msvc6.h"
#include "game/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/buildings/CWorkUpBuildingRole.hpp"

/* game globals and constants */
#define WORKUP_TYPE_ID        GAME_VAR(int, 0x00629478)   /* the role's type id (slot 0) */
#define WORKUP_KIND           2                            /* the constant of slot 28 (its meaning is not known) */
#define WORKUP_ENTRY_TABLE    0x0068CFB0u                  /* the table of the object entries (0x350 bytes each) */
#define WORKUP_ENTRY_SIZE     848u                         /* 0x350: the size of a table entry */
#define WORKUP_ENTRY_KIND     83u                          /* the kind nibble's factor in the entry index */
#define WORKUP_FLAG_10        0x10                         /* the flag bit set on the objects of the list (slot 18) */

/* the object's flags (+0x14) and the test of the value (slot 15 of the object) */
#define WORKUP_OBJECT_VSLOT_15 15

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

/* the destructor body and the scalar deleting destructor use the IBuildingRole vptr (0x5C4244) and the game's free (0x5AFEF6) */
#define IBUILDING_VTABLE_PTR ((void *)0x005C4244)

namespace game {
namespace roles {
namespace buildings {

/* the count of the id list: (end - begin) / 2, zero for a null begin */
int CWorkUpBuildingRole::ListCount() const
{
    return idsBegin ? (int)(idsEnd - idsBegin) : 0;
}

/* 0x425610 (thiscall, no arguments; ret 0) */
int CWorkUpBuildingRole::TypeId()
{
    return WORKUP_TYPE_ID;
}

/* 0x425620 (thiscall, one argument: the flags; ret 4) */
CWorkUpBuildingRole *CWorkUpBuildingRole::ScalarDeleting(unsigned flags)
{
    DestroyBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x41CF40 (thiscall, no arguments; ret 0) */
void CWorkUpBuildingRole::DestroyBody()
{
    game_delete(idsBegin);
    idsBegin = nullptr;
    idsEnd = nullptr;
    idsCap = 0;
    vtable = IBUILDING_VTABLE_PTR;
}

/* 0x425600 (thiscall, no arguments; ret 0) */
int CWorkUpBuildingRole::Kind()
{
    return WORKUP_KIND;
}

/* 0x444030 (thiscall, one argument: the object; ret 4) */
void CWorkUpBuildingRole::SetTableEntry(game::simulation::ObjectBase *object)
{
    if (object == nullptr)
        return;
    uint32_t kindPart = (uint32_t)(object->byte20 & 0xF);
    uint32_t index = kindPart * WORKUP_ENTRY_KIND + object->word0C;
    tableEntry = reinterpret_cast<void *>(WORKUP_ENTRY_TABLE + index * WORKUP_ENTRY_SIZE);
}

/* 0x41CF20 (thiscall, no arguments; ret 0) */
bool CWorkUpBuildingRole::ReturnTrue()
{
    return true;
}

/* 0x4449D0 (thiscall, no arguments; ret 0) */
bool CWorkUpBuildingRole::ReturnTrue11()
{
    return true;
}

/* 0x444340 (thiscall, one argument, unused; ret 4) */
void CWorkUpBuildingRole::NoOp(int unused)
{
}

/* 0x41CF30 (thiscall, two arguments, unused; ret 8) */
void CWorkUpBuildingRole::NoOp23(int a, int b)
{
}

/* 0x444730 and 0x4446A0 (thiscall, one argument: the value; ret 4) */
int CWorkUpBuildingRole::FindIdWithValue(int value)
{
    int i = 0;
    while (i < ListCount()) {
        game::simulation::ObjectBase *object = ROLE_OBJECT_TABLE[idsBegin[i]];
        int answer = ((int (CC_THISCALL *)(void *))VFUNC(object, WORKUP_OBJECT_VSLOT_15))(object);
        if (answer == value)
            break;
        ++i;
    }
    /* bug of the original kept: without a match, i is the count and the id read is past the end of the list
       (with an empty list the read is at the null begin) */
    return idsBegin[i];
}

/* 0x444970 (thiscall, two arguments: the flag, one unused; ret 8) */
void CWorkUpBuildingRole::SetFlag10ForAll(uint8_t set, int unused)
{
    for (int i = 0; i < ListCount(); ++i) {
        game::simulation::ObjectBase *object = ROLE_OBJECT_TABLE[idsBegin[i]];
        if (set)
            object->field14 |= WORKUP_FLAG_10;
        else
            object->field14 &= ~WORKUP_FLAG_10;
    }
}

}
}
}

/* the hook thunks (thiscall; each ends in its own ret N) */
CC_THISCALL int S4R_CWorkUpBuildingRole_TypeId(game::roles::buildings::CWorkUpBuildingRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CWorkUpBuildingRole *S4R_CWorkUpBuildingRole_ScalarDeleting(game::roles::buildings::CWorkUpBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_DestroyBody(game::roles::buildings::CWorkUpBuildingRole *self)
{
    self->DestroyBody();
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CWorkUpBuildingRole_Kind(game::roles::buildings::CWorkUpBuildingRole *self)
{
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_SetTableEntry(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *object)
{
    self->SetTableEntry(object);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CWorkUpBuildingRole_ReturnTrue(game::roles::buildings::CWorkUpBuildingRole *self)
{
    auto result = self->ReturnTrue();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CWorkUpBuildingRole_ReturnTrue11(game::roles::buildings::CWorkUpBuildingRole *self)
{
    auto result = self->ReturnTrue11();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_NoOp(game::roles::buildings::CWorkUpBuildingRole *self, int unused)
{
    self->NoOp(unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkUpBuildingRole_NoOp23(game::roles::buildings::CWorkUpBuildingRole *self, int a, int b)
{
    self->NoOp23(a, b);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CWorkUpBuildingRole_FindIdWithValue13(game::roles::buildings::CWorkUpBuildingRole *self, int value)
{
    auto result = self->FindIdWithValue(value);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CWorkUpBuildingRole_FindIdWithValue14(game::roles::buildings::CWorkUpBuildingRole *self, int value)
{
    auto result = self->FindIdWithValue(value);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_SetFlag10ForAll(game::roles::buildings::CWorkUpBuildingRole *self, uint8_t set, int unused)
{
    self->SetFlag10ForAll(set, unused);
    ROLE_NO_TAIL_JUMP();
}

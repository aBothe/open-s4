/* CMineRole.cpp - CMineRole (CMineRole.hpp): 0x434B10 (TypeId), 0x434B30 (ScalarDeleting), 0x434B00 (Kind), 0x434F80 (SetTableEntry),
   0x434B20 and 0x435530 (ReturnTrue, ReturnTrue11), 0x434AF0 (ReturnZero), 0x435540 (EnsureOwnerTask).
   Not rebuilt (original code): the destructor body 0x434B50 (called by ScalarDeleting), the debug dump 0x434D80, slot 3 0x4352E0,
   slot 5 0x435430, slot 6 0x434FC0, slot 14 0x435560, slot 19 0x4351A0, slot 22 0x435CA0, slot 23 0x435880 (see the header). */
#include "s4.h"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/CObjectList.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/buildings/CMineRole.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"

using game::simulation::CObjectList;

/* game globals and constants */
#define MINE_TYPE_ID          GAME_VAR(int, 0x00629218)   /* the role's type id (slot 0) */
#define MINE_KIND             7                            /* the constant of slot 28 (its meaning is not known) */
#define MINE_TASK_10          0x10                         /* the task given to the owner (slot 17) */
#define MINE_OWNER_FLAG       0x20000000                   /* the owner's flag that skips the task (slot 17) */

/* the destructor body of CMineRole (0x434B50, frees the lists): not rebuilt yet, called from ScalarDeleting */
#define MINE_DESTROY_BODY ((void (CC_THISCALL *)(void *))0x00434B50)

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace buildings {

/* 0x434B10 (thiscall, no arguments; ret 0) */
int CMineRole::TypeId()
{
    return MINE_TYPE_ID;
}

/* 0x434B30 (thiscall, one argument: the flags; ret 4) */
CMineRole *CMineRole::ScalarDeleting(unsigned flags)
{
    MINE_DESTROY_BODY(this);
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x434B00 (thiscall, no arguments; ret 0) */
int CMineRole::Kind()
{
    return MINE_KIND;
}

/* 0x434F80 (thiscall, one argument: the object; ret 4) */
void CMineRole::SetTableEntry(game::simulation::ObjectBase *object)
{
    if (object == nullptr)
        return;
    uint32_t kindPart = (uint32_t)(object->byte20 & 0xF);
    uint32_t index = kindPart * kBuildingTypeKindStep + object->word0C;
    tableEntry = BuildingTypeEntry(index);
}

/* 0x434B20 (thiscall, no arguments; ret 0) */
bool CMineRole::ReturnTrue()
{
    return true;
}

/* 0x435530 (thiscall, no arguments; ret 0) */
bool CMineRole::ReturnTrue11()
{
    return true;
}

/* 0x434AF0 (thiscall, one argument, unused; ret 4) */
int CMineRole::ReturnZero(int unused)
{
    return 0;
}

void CMineRole::NoOp23(int a, int b)
{
}

/* 0x435540 (thiscall, one argument, unused; ret 4) */
void CMineRole::EnsureOwnerTask(int unused)
{
    game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
    if ((owner->field14 & MINE_OWNER_FLAG) == 0)
        owner->RegisterForLogicUpdate(MINE_TASK_10);
}

}
}
}

/* the hook thunks (thiscall; each ends in its own ret N) */
CC_THISCALL int S4R_CMineRole_TypeId(game::roles::buildings::CMineRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CMineRole *S4R_CMineRole_ScalarDeleting(game::roles::buildings::CMineRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CMineRole_Kind(game::roles::buildings::CMineRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMineRole_SetTableEntry(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *object)
{
    self->SetTableEntry(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CMineRole_ReturnTrue(game::roles::buildings::CMineRole *self)
{
    auto result = self->ReturnTrue();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CMineRole_ReturnTrue11(game::roles::buildings::CMineRole *self)
{
    auto result = self->ReturnTrue11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CMineRole_ReturnZero(game::roles::buildings::CMineRole *self, int unused)
{
    auto result = self->ReturnZero(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMineRole_EnsureOwnerTask(game::roles::buildings::CMineRole *self, int unused)
{
    self->EnsureOwnerTask(unused);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CMineRole_NoOp23(game::roles::buildings::CMineRole *self, int a, int b)
{
    self->NoOp23(a, b);
    S4R_NO_TAIL_JUMP();
}

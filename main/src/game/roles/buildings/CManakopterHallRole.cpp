/* CManakopterHallRole.cpp - CManakopterHallRole (CManakopterHallRole.hpp): 0x4314A0 (TypeId), 0x431510 (ScalarDeleting), 0x431620
   (DestroyBody), 0x4314D0 (Kind), 0x431740 (SetTableEntry), 0x4314E0 and 0x4314F0 (ReturnTrue, ReturnTrue11), 0x4314B0 and 0x4314C0
   (ReturnZero, slots 13 and 14), 0x431500 (NoOp23).
   Not rebuilt (original code): the debug dump 0x431630, slot 3 0x4317F0, slot 5 0x431A10, slot 6 0x431780, slot 17 0x431AA0,
   slot 19 0x4317E0, slot 22 0x431A90 (see the header). */
#include "s4.h"
#include "msvc6.h"
#include "game/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/buildings/CManakopterHallRole.hpp"

/* game globals and constants */
#define MANA_TYPE_ID          GAME_VAR(int, 0x00628AB8)   /* the role's type id (slot 0) */
#define MANA_KIND             0x15                         /* the constant of slot 28 (its meaning is not known) */
#define MANA_ENTRY_TABLE      0x0068CFB0u                  /* the table of the object entries (0x350 bytes each) */
#define MANA_ENTRY_SIZE       848u                         /* 0x350: the size of a table entry */
#define MANA_ENTRY_KIND       83u                          /* the kind nibble's factor in the entry index */

/* the IBuildingRole vptr (0x5C4244) that the destructor body stores */
#define MANA_IBUILDING_VTABLE ((void *)0x005C4244)

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

namespace game {
namespace roles {
namespace buildings {

/* 0x4314A0 (thiscall, no arguments; ret 0) */
int CManakopterHallRole::TypeId()
{
    return MANA_TYPE_ID;
}

/* 0x431510 (thiscall, one argument: the flags; ret 4) */
CManakopterHallRole *CManakopterHallRole::ScalarDeleting(unsigned flags)
{
    DestroyBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x431620 (thiscall, no arguments; ret 0) */
void CManakopterHallRole::DestroyBody()
{
    vtable = MANA_IBUILDING_VTABLE;
}

/* 0x4314D0 (thiscall, no arguments; ret 0) */
int CManakopterHallRole::Kind()
{
    return MANA_KIND;
}

/* 0x431740 (thiscall, one argument: the object; ret 4) */
void CManakopterHallRole::SetTableEntry(game::simulation::ObjectBase *object)
{
    if (object == nullptr)
        return;
    uint32_t kindPart = (uint32_t)(object->byte20 & 0xF);
    uint32_t index = kindPart * MANA_ENTRY_KIND + object->word0C;
    tableEntry = reinterpret_cast<void *>(MANA_ENTRY_TABLE + index * MANA_ENTRY_SIZE);
}

/* 0x4314E0 (thiscall, no arguments; ret 0) */
bool CManakopterHallRole::ReturnTrue()
{
    return true;
}

/* 0x4314F0 (thiscall, no arguments; ret 0) */
bool CManakopterHallRole::ReturnTrue11()
{
    return true;
}

/* 0x4314B0 and 0x4314C0 (thiscall, one argument, unused; ret 4) */
int CManakopterHallRole::ReturnZero(int unused)
{
    return 0;
}

/* 0x431500 (thiscall, two arguments, unused; ret 8) */
void CManakopterHallRole::NoOp23(int a, int b)
{
}

}
}
}

/* the hook thunks (thiscall; each ends in its own ret N) */
CC_THISCALL int S4R_CManakopterHallRole_TypeId(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CManakopterHallRole *S4R_CManakopterHallRole_ScalarDeleting(game::roles::buildings::CManakopterHallRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CManakopterHallRole_DestroyBody(game::roles::buildings::CManakopterHallRole *self)
{
    self->DestroyBody();
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CManakopterHallRole_Kind(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CManakopterHallRole_SetTableEntry(game::roles::buildings::CManakopterHallRole *self, game::simulation::ObjectBase *object)
{
    self->SetTableEntry(object);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CManakopterHallRole_ReturnTrue(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->ReturnTrue();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CManakopterHallRole_ReturnTrue11(game::roles::buildings::CManakopterHallRole *self)
{
    auto result = self->ReturnTrue11();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CManakopterHallRole_ReturnZero13(game::roles::buildings::CManakopterHallRole *self, int unused)
{
    auto result = self->ReturnZero(unused);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CManakopterHallRole_ReturnZero14(game::roles::buildings::CManakopterHallRole *self, int unused)
{
    auto result = self->ReturnZero(unused);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CManakopterHallRole_NoOp23(game::roles::buildings::CManakopterHallRole *self, int a, int b)
{
    self->NoOp23(a, b);
    ROLE_NO_TAIL_JUMP();
}

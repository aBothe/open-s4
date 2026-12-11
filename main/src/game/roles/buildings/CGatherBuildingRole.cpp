/* CGatherBuildingRole.cpp - CGatherBuildingRole (CGatherBuildingRole.hpp): 0x4254A0 (Destruct), 0x425480 (slot 2), 0x4305D0 (slot 1),
   0x425450 (slot 0), 0x430790 (slot 19), 0x430A90 (slot 11), 0x425460 (slot 10), 0x425410 (slot 13), 0x425420 (slot 14),
   0x425430 (slot 17), 0x425470 (slot 23), 0x425440 (slot 28).
   Not rebuilt yet (original code): slot 3 (0x4307F0), slot 5 (0x430A20), slot 6 (0x4306A0), slot 7 (0x430630, the type setter
   with the 0x72E154 kind table), slot 22 (0x430AA0, the trace of the state), the stream constructor (0x430540). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CGatherBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/ObjectBase.hpp"
#include "game/SaveStream.hpp"

/* game globals and the vtable of the base */
#define GATHER_TYPE_ID        GAME_VAR(int, 0x00628AB0)   /* the role's type id (slot 0) */
#define GATHER_VTABLE        ((void *)0x005C4244)         /* the vptr of IBuildingRole, stored by the destructor body */
#define GATHER_TYPE_COUNT_OFFSET  0x1E0                  /* byte of the type entry: the count of the type's kind, zero means none */

namespace game {
namespace roles {
namespace buildings {

/* 0x4254A0 (thiscall, no arguments; ret 0): the destructor body, stores the IBuildingRole vptr */
void CGatherBuildingRole::Destruct()
{
    vtable = GATHER_VTABLE;
}

/* 0x425480 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CGatherBuildingRole *CGatherBuildingRole::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x4305D0 (thiscall, one argument: the stream; ret 4): virtual slot 1. The base dump, then the constant 1 (unsigned) and the
   word at +0x17C, each written between the stream's spaces: " ", "1", " ", " ", the word, " " (the original's calls in this
   order; the second space comes from the second group's first write). */
void CGatherBuildingRole::Dump(void *stream)
{
    IBuildingRole::Dump(stream);
    SAVE_CHAR(stream, ' ');
    SAVE_UINT(stream, 1);
    SAVE_CHAR(stream, ' ');
    SAVE_CHAR(stream, ' ');
    SAVE_USHORT(stream, foundId);
    SAVE_CHAR(stream, ' ');
}

/* 0x425450 (thiscall, no arguments; ret 0): virtual slot 0 */
int CGatherBuildingRole::TypeId()
{
    return GATHER_TYPE_ID;
}

/* 0x430790 (thiscall, two arguments: the building object and the object id; ret 8): virtual slot 19 */
bool CGatherBuildingRole::Start(game::simulation::ObjectBase *building, int id)
{
    byte1D = 1;
    targetId = (uint16_t)id;
    game::simulation::ObjectBase *target = ROLE_OBJECT_TABLE[id];
    target->field14 &= ~0x100;
    uint8_t kindCount = *(reinterpret_cast<uint8_t *>(typeEntry) + GATHER_TYPE_COUNT_OFFSET);
    if (kindCount != 0) {
        flag05 = 0;
        building->SetTaskByManager(0x0E);
        active = 2;
    } else {
        building->SetTaskByManager(0x1F);
    }
    return true;
}

/* 0x430A90 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CGatherBuildingRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x425460 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CGatherBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x425410 (thiscall, one argument, unused; ret 4): virtual slot 13 */
uint32_t CGatherBuildingRole::ReturnZeroSlot13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425420 (thiscall, one argument, unused; ret 4): virtual slot 14 */
uint32_t CGatherBuildingRole::FoundIdSlot14(int unused)
{
    (void)unused;
    return foundId;
}

/* 0x425430 (thiscall, one argument, unused; ret 4): virtual slot 17 */
void CGatherBuildingRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x425470 (thiscall, two arguments; ret 8): virtual slot 23 */
void CGatherBuildingRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x425440 (thiscall, no arguments; ret 0): virtual slot 28 */
int CGatherBuildingRole::ReturnSixSlot28()
{
    return 6;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

CC_THISCALL void S4R_CGatherBuildingRole_Destruct(game::roles::buildings::CGatherBuildingRole *self)
{
    self->Destruct();
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CGatherBuildingRole *S4R_CGatherBuildingRole_ScalarDeleting(game::roles::buildings::CGatherBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGatherBuildingRole_Dump(game::roles::buildings::CGatherBuildingRole *self, void *stream)
{
    self->Dump(stream);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CGatherBuildingRole_TypeId(game::roles::buildings::CGatherBuildingRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CGatherBuildingRole_Start(game::roles::buildings::CGatherBuildingRole *self, game::simulation::ObjectBase *building, int id)
{
    auto result = self->Start(building, id);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CGatherBuildingRole_ReturnTrueSlot11(game::roles::buildings::CGatherBuildingRole *self)
{
    auto result = self->ReturnTrueSlot11();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CGatherBuildingRole_ReturnTrueSlot10(game::roles::buildings::CGatherBuildingRole *self)
{
    auto result = self->ReturnTrueSlot10();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGatherBuildingRole_ReturnZeroSlot13(game::roles::buildings::CGatherBuildingRole *self, int unused)
{
    auto result = self->ReturnZeroSlot13(unused);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGatherBuildingRole_FoundIdSlot14(game::roles::buildings::CGatherBuildingRole *self, int unused)
{
    auto result = self->FoundIdSlot14(unused);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGatherBuildingRole_NoOpSlot17(game::roles::buildings::CGatherBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGatherBuildingRole_NoOpSlot23(game::roles::buildings::CGatherBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CGatherBuildingRole_ReturnSixSlot28(game::roles::buildings::CGatherBuildingRole *self)
{
    auto result = self->ReturnSixSlot28();
    ROLE_NO_TAIL_JUMP();
    return result;
}

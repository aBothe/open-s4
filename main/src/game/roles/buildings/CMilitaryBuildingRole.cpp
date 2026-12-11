/* CMilitaryBuildingRole.cpp - CMilitaryBuildingRole (CMilitaryBuildingRole.hpp): 0x425390 (ScalarDeleting), 0x4253B0 (ReleaseBuffers),
   0x425380 (TypeId), 0x425370 (Kind), 0x432230 (SetEntry).
   Not rebuilt yet (original code): the dump 0x431F90 (slot 1), 0x432CA0 (slot 5), 0x432270 (slot 6), 0x433120 (slot 27), the
   factory 0x424E52 (the allocation and the constructor's stores), and the slots shared with CCastleRole (3, 4, 10, 11, 13, 14, 17,
   19, 20, 22, 23, 25, 29, 31 at 0x432C00, 0x432F40, 0x432F80, 0x432FD0, 0x425340, 0x425350, 0x425360, 0x432790, 0x433340,
   0x434300, 0x4341C0, 0x433000, 0x433070, 0x434750). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CMilitaryBuildingRole.hpp"
#include "game/ObjectBase.hpp"

/* game globals and original functions */
#define MILITARY_TYPE_ID     GAME_VAR(int, 0x006291E4)              /* the role's type id (slot 0) */
#define MILITARY_KIND        0xA                                     /* the military building's kind number (slot 28) */
#define MILITARY_VTABLE      ((void *)0x005C4244)                    /* the vptr that the destructor body stores (IBuildingRole) */
#define MILITARY_FREE        ((void (CC_CDECL *)(void *))0x005AFEF6) /* the block free (cdecl, one argument) */

/* the building type table: 0x350-byte entries; the index is 83 * (the low nibble of +0x20) + the word at +0x0C */
#define BUILDING_TYPE_TABLE  reinterpret_cast<char *>(static_cast<uintptr_t>(0x0068CFB0))
#define BUILDING_TYPE_ENTRY_SIZE 0x350
#define BUILDING_TYPE_KIND_STEP  83

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the table entry of an object's type (the arithmetic of the original at 0x432230) */
void *TypeEntryOf(game::simulation::ObjectBase *obj)
{
    uint32_t kind = obj->byte20 & 0xF;
    uint32_t index = kind * BUILDING_TYPE_KIND_STEP + obj->word0C;
    return BUILDING_TYPE_TABLE + index * BUILDING_TYPE_ENTRY_SIZE;
}

}

/* 0x425390 (thiscall, one argument: the flags; ret 4) */
CMilitaryBuildingRole *CMilitaryBuildingRole::ScalarDeleting(unsigned flags)
{
    ReleaseBuffers();
    if (flags & 1)
        MILITARY_FREE(this);
    return this;
}

/* 0x4253B0 (thiscall, no arguments; ret 0) */
void CMilitaryBuildingRole::ReleaseBuffers()
{
    MILITARY_FREE(buffer1AC);
    buffer1AC = nullptr;
    field1B0 = 0;
    field1B4 = 0;
    MILITARY_FREE(buffer19C);
    buffer19C = nullptr;
    field1A0 = 0;
    field1A4 = 0;
    vtable = MILITARY_VTABLE;
}

/* 0x425380 (thiscall, no arguments; ret 0) */
int CMilitaryBuildingRole::TypeId()
{
    return MILITARY_TYPE_ID;
}

/* 0x425370 (thiscall, no arguments; ret 0) */
int CMilitaryBuildingRole::Kind()
{
    return MILITARY_KIND;
}

/* 0x432230 (thiscall, one argument: the object; ret 4) */
void CMilitaryBuildingRole::SetEntry(game::simulation::ObjectBase *obj)
{
    typeEntry = TypeEntryOf(obj);
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

CC_THISCALL game::roles::buildings::CMilitaryBuildingRole *S4R_CMilitaryBuildingRole_ScalarDeleting(game::roles::buildings::CMilitaryBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_ReleaseBuffers(game::roles::buildings::CMilitaryBuildingRole *self)
{
    self->ReleaseBuffers();
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CMilitaryBuildingRole_TypeId(game::roles::buildings::CMilitaryBuildingRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CMilitaryBuildingRole_Kind(game::roles::buildings::CMilitaryBuildingRole *self)
{
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMilitaryBuildingRole_SetEntry(game::roles::buildings::CMilitaryBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    ROLE_NO_TAIL_JUMP();
}

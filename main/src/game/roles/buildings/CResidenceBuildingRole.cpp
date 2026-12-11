/* CResidenceBuildingRole.cpp - CResidenceBuildingRole (CResidenceBuildingRole.hpp): 0x425520 (ScalarDeleting), 0x425540 (Release),
   0x4254F0 (TypeId), 0x4254E0 (Kind), 0x425500 (ReturnTrue), 0x4254B0 (Zero13), 0x4254C0 (Zero14), 0x4254D0 (NoOp17),
   0x425510 (NoOp23), 0x4378F0 (BaseStepThrough), 0x437630 (SetEntry).
   Not rebuilt yet (original code): the dump 0x4374E0 (slot 1), 0x437690 (slot 3), 0x437540 (slot 6), 0x437930 (slot 11),
   0x437970 (slot 22), and the factory 0x424F76 (the object's allocation and the call of the constructor 0x428D10). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CResidenceBuildingRole.hpp"
#include "game/ObjectBase.hpp"
#include "game/CBuilding.hpp"

/* game globals and original functions */
#define RESIDENCE_TYPE_ID    GAME_VAR(int, 0x00629220)              /* the role's type id (slot 0) */
#define RESIDENCE_KIND       0xE                                     /* the residence's kind number (slot 28) */
#define RESIDENCE_VTABLE     ((void *)0x005C4244)                    /* the vptr that Release stores (IBuildingRole) */
#define RESIDENCE_FREE       ((void (CC_CDECL *)(void *))0x005AFEF6) /* the block free (cdecl, one argument) */

/* the building type table: 0x350-byte entries; the index is 83 * (the low nibble of +0x20) + the word at +0x0C */
#define BUILDING_TYPE_TABLE  reinterpret_cast<char *>(static_cast<uintptr_t>(0x0068CFB0))
#define BUILDING_TYPE_ENTRY_SIZE 0x350
#define BUILDING_TYPE_KIND_STEP  83

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the table entry of an object's type (the arithmetic of the original at 0x437630) */
void *TypeEntryOf(game::simulation::ObjectBase *obj)
{
    uint32_t kind = obj->byte20 & 0xF;
    uint32_t index = kind * BUILDING_TYPE_KIND_STEP + obj->word0C;
    return BUILDING_TYPE_TABLE + index * BUILDING_TYPE_ENTRY_SIZE;
}

}

/* 0x425520 (thiscall, one argument: the flags; ret 4) */
CResidenceBuildingRole *CResidenceBuildingRole::ScalarDeleting(unsigned flags)
{
    Release();
    if (flags & 1)
        RESIDENCE_FREE(this);
    return this;
}

/* 0x425540 (thiscall, no arguments; ret 0) */
void CResidenceBuildingRole::Release()
{
    vtable = RESIDENCE_VTABLE;
}

/* 0x4254F0 (thiscall, no arguments; ret 0) */
int CResidenceBuildingRole::TypeId()
{
    return RESIDENCE_TYPE_ID;
}

/* 0x4254E0 (thiscall, no arguments; ret 0) */
int CResidenceBuildingRole::Kind()
{
    return RESIDENCE_KIND;
}

/* 0x425500 (thiscall, no arguments; ret 0) */
bool CResidenceBuildingRole::ReturnTrue()
{
    return true;
}

/* 0x4254B0 (thiscall, one argument; ret 4) */
int CResidenceBuildingRole::Zero13(int unused)
{
    return 0;
}

/* 0x4254C0 (thiscall, one argument; ret 4) */
int CResidenceBuildingRole::Zero14(int unused)
{
    return 0;
}

/* 0x4254D0 (thiscall, one argument; ret 4) */
void CResidenceBuildingRole::NoOp17(int unused)
{
}

/* 0x425510 (thiscall, two arguments; ret 8) */
void CResidenceBuildingRole::NoOp23(int a, int b)
{
}

/* 0x4378F0 (thiscall, two arguments: the building, the second argument; ret 8): the base step through the virtual
   slot 4 (IBuildingRole::BaseStep), then the gfx call 0x586370 on the global at 0xA32A1C with (the second argument,
   the low nibble of the building's byte +0x20, the word +0x0C of the building, 1, this + 0x4C).
   The rebuild first returned after the slot-4 call and left this call out; the missing call made the next gfx
   frame read a null entry (crash in GfxEngine.dll, found with the building test map). */
void CResidenceBuildingRole::BaseStepThrough(game::simulation::CBuilding *building, int arg2)
{
    ((void (CC_THISCALL *)(void *, game::simulation::CBuilding *))VFUNC(this, 4))(this, building);
    uint8_t *raw = reinterpret_cast<uint8_t *>(building);
    int      kind = raw[0x20] & 0xF;
    uint16_t word = *reinterpret_cast<uint16_t *>(raw + 0x0C);
    void    *gfx = GAME_VAR(void *, 0x00A32A1C);
    void    *sub = reinterpret_cast<uint8_t *>(this) + 0x4C;
    ((int (CC_THISCALL *)(void *, int, int, int, int, void *))0x00586370)(gfx, arg2, kind, (int)word, 1, sub);
}

/* 0x437630 (thiscall, one argument: the object; ret 4) */
void CResidenceBuildingRole::SetEntry(game::simulation::ObjectBase *obj)
{
    typeEntry = TypeEntryOf(obj);
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

CC_THISCALL game::roles::buildings::CResidenceBuildingRole *S4R_CResidenceBuildingRole_ScalarDeleting(game::roles::buildings::CResidenceBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CResidenceBuildingRole_Release(game::roles::buildings::CResidenceBuildingRole *self)
{
    self->Release();
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CResidenceBuildingRole_TypeId(game::roles::buildings::CResidenceBuildingRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CResidenceBuildingRole_Kind(game::roles::buildings::CResidenceBuildingRole *self)
{
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CResidenceBuildingRole_ReturnTrue(game::roles::buildings::CResidenceBuildingRole *self)
{
    auto result = self->ReturnTrue();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CResidenceBuildingRole_Zero13(game::roles::buildings::CResidenceBuildingRole *self, int unused)
{
    auto result = self->Zero13(unused);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CResidenceBuildingRole_Zero14(game::roles::buildings::CResidenceBuildingRole *self, int unused)
{
    auto result = self->Zero14(unused);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CResidenceBuildingRole_NoOp17(game::roles::buildings::CResidenceBuildingRole *self, int unused)
{
    self->NoOp17(unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CResidenceBuildingRole_NoOp23(game::roles::buildings::CResidenceBuildingRole *self, int a, int b)
{
    self->NoOp23(a, b);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CResidenceBuildingRole_BaseStepThrough(game::roles::buildings::CResidenceBuildingRole *self, game::simulation::CBuilding *building, int unused)
{
    self->BaseStepThrough(building, unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CResidenceBuildingRole_SetEntry(game::roles::buildings::CResidenceBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    ROLE_NO_TAIL_JUMP();
}

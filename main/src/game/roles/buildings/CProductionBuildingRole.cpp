/* CProductionBuildingRole.cpp - CProductionBuildingRole (CProductionBuildingRole.hpp): 0x4252C0 (Destruct), 0x4252A0 (slot 2),
   0x436160 (slot 1), 0x425260 (slot 0), 0x436330 (slot 7), 0x436D10 (slot 14), 0x436DC0 (slot 13), 0x437310 (slot 18),
   0x425270 (slot 10), 0x425280 (slot 11), 0x436680 (slot 17), 0x425290 (slot 23), 0x425250 (slot 28).
   Not rebuilt yet (original code): slot 3 (0x436690), slot 5 (0x436B90), slot 6 (0x436370), slot 19 (0x436520),
   slot 22 (0x437120), the stream constructor (around 0x436000) and the factory's inline constructor (0x424CE0). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CProductionBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/ObjectBase.hpp"
#include "game/SaveStream.hpp"

/* game globals and the constants of the type table */
#define PRODUCTION_TYPE_ID    GAME_VAR(int, 0x0062921C)   /* the role's type id (slot 0) */
#define PRODUCTION_VTABLE     ((void *)0x005C4244)        /* the vptr of IBuildingRole, stored by the destructor body */
#define PRODUCTION_TYPE_TABLE 0x0068CFB0u                 /* the building type table: 848-byte records */
#define PRODUCTION_TYPE_SIZE  848u
#define PRODUCTION_OBJECT_FLAG_MARK 0x10                  /* bit of field14 of a listed object (set or cleared by slot 18) */
#define PRODUCTION_VCALL_KIND_SLOT  15                    /* the object's virtual slot that the list searches compare with */

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the number of items of a list: (end - begin) / elementSize, zero for an empty list (the original's sar for the word lists) */
unsigned WordCount(const uint16_t *begin, const uint16_t *end)
{
    if (begin == nullptr)
        return 0;
    return (unsigned)(end - begin);
}

unsigned ByteCount(const uint8_t *begin, const uint8_t *end)
{
    if (begin == nullptr)
        return 0;
    return (unsigned)(end - begin);
}

}

/* 0x4252C0 (thiscall, no arguments; ret 0): the destructor body */
void CProductionBuildingRole::Destruct()
{
    game_delete(listC);
    listC = nullptr;
    listCEnd = nullptr;
    listCCap = nullptr;
    game_delete(listB);
    listB = nullptr;
    listBEnd = nullptr;
    listBCap = nullptr;
    game_delete(listA);
    listA = nullptr;
    listAEnd = nullptr;
    listACap = nullptr;
    vtable = PRODUCTION_VTABLE;
}

/* 0x4252A0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CProductionBuildingRole *CProductionBuildingRole::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x436160 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump */
void CProductionBuildingRole::Dump(void *stream)
{
    IBuildingRole::Dump(stream);
    SAVE_CHAR(stream, ' ');
    SAVE_UINT(stream, 2);
    SAVE_CHAR(stream, ' ');
    SAVE_CHAR(stream, ' ');
    SAVE_INT(stream, workA);
    SAVE_CHAR(stream, ' ');
    SAVE_CHAR(stream, ' ');
    SAVE_INT(stream, workB);
    SAVE_CHAR(stream, ' ');

    /* the first word list: its count, then each item */
    unsigned countA = WordCount(listA, listAEnd);
    SAVE_CHAR(stream, ' ');
    SAVE_UINT(stream, countA);
    SAVE_CHAR(stream, ' ');
    for (unsigned i = 0; i < countA; i++) {
        SAVE_CHAR(stream, ' ');
        SAVE_USHORT(stream, listA[i]);
        SAVE_CHAR(stream, ' ');
    }

    /* the second word list */
    unsigned countB = WordCount(listB, listBEnd);
    SAVE_CHAR(stream, ' ');
    SAVE_UINT(stream, countB);
    SAVE_CHAR(stream, ' ');
    for (unsigned i = 0; i < countB; i++) {
        SAVE_CHAR(stream, ' ');
        SAVE_USHORT(stream, listB[i]);
        SAVE_CHAR(stream, ' ');
    }

    /* the byte list: its count (in bytes), then each item as an int */
    unsigned countC = ByteCount(listC, listCEnd);
    SAVE_CHAR(stream, ' ');
    SAVE_UINT(stream, countC);
    SAVE_CHAR(stream, ' ');
    for (unsigned i = 0; i < countC; i++) {
        SAVE_CHAR(stream, ' ');
        SAVE_INT(stream, listC[i]);
        SAVE_CHAR(stream, ' ');
    }
}

/* 0x425260 (thiscall, no arguments; ret 0): virtual slot 0 */
int CProductionBuildingRole::TypeId()
{
    return PRODUCTION_TYPE_ID;
}

/* 0x436330 (thiscall, one argument: the building object; ret 4): virtual slot 7, the type setter */
void CProductionBuildingRole::SetType(game::simulation::ObjectBase *building)
{
    unsigned index = 83u * (building->byte20 & 0xF) + building->word0C;
    typeEntry = reinterpret_cast<void *>(PRODUCTION_TYPE_TABLE + PRODUCTION_TYPE_SIZE * index);
}

/* 0x436DC0 (thiscall, one argument: the kind; ret 4): virtual slot 13. Searches the second list only */
uint32_t CProductionBuildingRole::FindInSecondList(int kind)
{
    if (listB == nullptr)
        return 0;
    unsigned count = WordCount(listB, listBEnd);
    for (unsigned i = 0; i < count; i++) {
        game::simulation::ObjectBase *obj = ROLE_OBJECT_TABLE[listB[i]];
        if (((int (CC_THISCALL *)(void *))VFUNC(obj, PRODUCTION_VCALL_KIND_SLOT))(obj) == kind)
            return listB[i];
    }
    return 0;
}

/* 0x436D10 (thiscall, one argument: the kind; ret 4): virtual slot 14. Searches the second list, then the first one */
uint32_t CProductionBuildingRole::FindInEitherList(int kind)
{
    if (listB != nullptr) {
        unsigned count = WordCount(listB, listBEnd);
        for (unsigned i = 0; i < count; i++) {
            game::simulation::ObjectBase *obj = ROLE_OBJECT_TABLE[listB[i]];
            if (((int (CC_THISCALL *)(void *))VFUNC(obj, PRODUCTION_VCALL_KIND_SLOT))(obj) == kind)
                return listB[i];
        }
    }
    if (listA != nullptr) {
        unsigned count = WordCount(listA, listAEnd);
        for (unsigned i = 0; i < count; i++) {
            game::simulation::ObjectBase *obj = ROLE_OBJECT_TABLE[listA[i]];
            if (((int (CC_THISCALL *)(void *))VFUNC(obj, PRODUCTION_VCALL_KIND_SLOT))(obj) == kind)
                return listA[i];
        }
    }
    return 0;
}

/* 0x437310 (thiscall, two arguments, the first unused, the flag; ret 8): virtual slot 18 */
void CProductionBuildingRole::SetListMarks(int unused, bool set)
{
    (void)unused;
    if (listA != nullptr) {
        unsigned count = WordCount(listA, listAEnd);
        for (unsigned i = 0; i < count; i++) {
            game::simulation::ObjectBase *obj = ROLE_OBJECT_TABLE[listA[i]];
            if (set)
                obj->field14 |= PRODUCTION_OBJECT_FLAG_MARK;
            else
                obj->field14 &= ~PRODUCTION_OBJECT_FLAG_MARK;
        }
    }
    if (listB != nullptr) {
        unsigned count = WordCount(listB, listBEnd);
        for (unsigned i = 0; i < count; i++) {
            game::simulation::ObjectBase *obj = ROLE_OBJECT_TABLE[listB[i]];
            if (set)
                obj->field14 |= PRODUCTION_OBJECT_FLAG_MARK;
            else
                obj->field14 &= ~PRODUCTION_OBJECT_FLAG_MARK;
        }
    }
}

/* 0x425270 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CProductionBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x425280 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CProductionBuildingRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x436680 (thiscall, one argument, unused; ret 4): virtual slot 17 */
void CProductionBuildingRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x425290 (thiscall, two arguments; ret 8): virtual slot 23 */
void CProductionBuildingRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x425250 (thiscall, no arguments; ret 0): virtual slot 28 */
int CProductionBuildingRole::ReturnFourSlot28()
{
    return 4;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

CC_THISCALL void S4R_CProductionBuildingRole_Destruct(game::roles::buildings::CProductionBuildingRole *self)
{
    self->Destruct();
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CProductionBuildingRole *S4R_CProductionBuildingRole_ScalarDeleting(game::roles::buildings::CProductionBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CProductionBuildingRole_Dump(game::roles::buildings::CProductionBuildingRole *self, void *stream)
{
    self->Dump(stream);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CProductionBuildingRole_TypeId(game::roles::buildings::CProductionBuildingRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CProductionBuildingRole_SetType(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *building)
{
    self->SetType(building);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CProductionBuildingRole_FindInSecondList(game::roles::buildings::CProductionBuildingRole *self, int kind)
{
    auto result = self->FindInSecondList(kind);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CProductionBuildingRole_FindInEitherList(game::roles::buildings::CProductionBuildingRole *self, int kind)
{
    auto result = self->FindInEitherList(kind);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CProductionBuildingRole_SetListMarks(game::roles::buildings::CProductionBuildingRole *self, int unused, uint8_t set)
{
    self->SetListMarks(unused, set != 0);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CProductionBuildingRole_ReturnTrueSlot10(game::roles::buildings::CProductionBuildingRole *self)
{
    auto result = self->ReturnTrueSlot10();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CProductionBuildingRole_ReturnTrueSlot11(game::roles::buildings::CProductionBuildingRole *self)
{
    auto result = self->ReturnTrueSlot11();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CProductionBuildingRole_NoOpSlot17(game::roles::buildings::CProductionBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CProductionBuildingRole_NoOpSlot23(game::roles::buildings::CProductionBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CProductionBuildingRole_ReturnFourSlot28(game::roles::buildings::CProductionBuildingRole *self)
{
    auto result = self->ReturnFourSlot28();
    ROLE_NO_TAIL_JUMP();
    return result;
}

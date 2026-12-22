/* CProductionBuildingRole.cpp - CProductionBuildingRole (CProductionBuildingRole.hpp): 0x4252C0 (Destruct), 0x4252A0 (slot 2),
   0x436160 (slot 1), 0x425260 (slot 0), 0x436330 (slot 7), 0x436D10 (slot 14), 0x436DC0 (slot 13), 0x437310 (slot 18),
   0x425270 (slot 10), 0x425280 (slot 11), 0x436680 (slot 17), 0x425290 (slot 23), 0x425250 (slot 28).
   Not rebuilt yet (original code): slot 3 (0x436690), slot 5 (0x436B90), slot 6 (0x436370), slot 19 (0x436520),
   slot 22 (0x437120), the stream constructor (around 0x436000) and the factory's inline constructor (0x424CE0). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CProductionBuildingRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CPileManager.hpp"
#include "msvc6_stream.h"
#include "resources/CGfxManager.hpp"
#include "game/CPlayerManager.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and the constants of the type table */
#define PRODUCTION_TYPE_ID    GAME_VAR(int, 0x0062921C)   /* the role's type id (slot 0) */
#define PRODUCTION_VCALL_KIND_SLOT  15                    /* the object's virtual slot that the list searches compare with */

namespace game {
namespace roles {
namespace buildings {

/* 0x436B90 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the object;
   the building image (0x586370, the job counters at +0x4C); the group record's byte (the table 0x7D19C4, 48 bytes per group,
   the byte at out+0x2CB); the level image (StoreLevelImage); the base's 0x429930 (the out block and the group); when byte +0x1D
   is 1, the object-image record (0x4544B0) of the target object at out+0xC8; then the records of list A (+0x184) and list B
   (+0x194), from out+0x218 on (AddListedRecords). The out block's layout is not named yet. */
void game::roles::buildings::CProductionBuildingRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    const uint32_t player = building.Player();
    StorePlayerColour(record, player);
    StoreLevelImage(record);
    StoreBaseImages(record, player);
    StoreTargetImage(record.targets[0]);
    game::simulation::DrawRecord::PileImage *next = record.piles;
    AddListedRecords(listA, listAEnd, next);
    AddListedRecords(listB, listBEnd, next);
}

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
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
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
void CProductionBuildingRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    stream << (char)(' ');
    stream << (unsigned)(2);
    stream << (char)(' ');
    stream << (char)(' ');
    stream << (int)(workA);
    stream << (char)(' ');
    stream << (char)(' ');
    stream << (int)(workB);
    stream << (char)(' ');

    /* the first word list: its count, then each item */
    unsigned countA = WordCount(listA, listAEnd);
    stream << (char)(' ');
    stream << (unsigned)(countA);
    stream << (char)(' ');
    for (unsigned i = 0; i < countA; i++) {
        stream << (char)(' ');
        stream << (uint16_t)(listA[i]);
        stream << (char)(' ');
    }

    /* the second word list */
    unsigned countB = WordCount(listB, listBEnd);
    stream << (char)(' ');
    stream << (unsigned)(countB);
    stream << (char)(' ');
    for (unsigned i = 0; i < countB; i++) {
        stream << (char)(' ');
        stream << (uint16_t)(listB[i]);
        stream << (char)(' ');
    }

    /* the byte list: its count (in bytes), then each item as an int */
    unsigned countC = ByteCount(listC, listCEnd);
    stream << (char)(' ');
    stream << (unsigned)(countC);
    stream << (char)(' ');
    for (unsigned i = 0; i < countC; i++) {
        stream << (char)(' ');
        stream << (int)(listC[i]);
        stream << (char)(' ');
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
    unsigned index = 83u * (static_cast<unsigned>(building->Race())) + building->type;
    typeEntry = BuildingTypeEntry(index);
}

/* 0x436DC0 (thiscall, one argument: the kind; ret 4): virtual slot 13. Searches the second list only */
uint32_t CProductionBuildingRole::FindInSecondList(int kind)
{
    if (listB == nullptr)
        return 0;
    unsigned count = WordCount(listB, listBEnd);
    for (unsigned i = 0; i < count; i++) {
        game::simulation::ObjectBase *obj = CObjectList::Instance()[listB[i]];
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
            game::simulation::ObjectBase *obj = CObjectList::Instance()[listB[i]];
            if (((int (CC_THISCALL *)(void *))VFUNC(obj, PRODUCTION_VCALL_KIND_SLOT))(obj) == kind)
                return listB[i];
        }
    }
    if (listA != nullptr) {
        unsigned count = WordCount(listA, listAEnd);
        for (unsigned i = 0; i < count; i++) {
            game::simulation::ObjectBase *obj = CObjectList::Instance()[listA[i]];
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
            game::simulation::ObjectBase *obj = CObjectList::Instance()[listA[i]];
            if (set)
                obj->AddFlag(ObjectFlags::Marked);
            else
                obj->RemoveFlag(ObjectFlags::Marked);
        }
    }
    if (listB != nullptr) {
        unsigned count = WordCount(listB, listBEnd);
        for (unsigned i = 0; i < count; i++) {
            game::simulation::ObjectBase *obj = CObjectList::Instance()[listB[i]];
            if (set)
                obj->AddFlag(ObjectFlags::Marked);
            else
                obj->RemoveFlag(ObjectFlags::Marked);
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

CC_THISCALL void S4R_CProductionBuildingRole_Destruct(game::roles::buildings::CProductionBuildingRole *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CProductionBuildingRole *S4R_CProductionBuildingRole_ScalarDeleting(game::roles::buildings::CProductionBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CProductionBuildingRole_Dump(game::roles::buildings::CProductionBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CProductionBuildingRole_TypeId(game::roles::buildings::CProductionBuildingRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CProductionBuildingRole_SetType(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *building)
{
    self->SetType(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CProductionBuildingRole_FindInSecondList(game::roles::buildings::CProductionBuildingRole *self, int kind)
{
    auto result = self->FindInSecondList(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CProductionBuildingRole_FindInEitherList(game::roles::buildings::CProductionBuildingRole *self, int kind)
{
    auto result = self->FindInEitherList(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CProductionBuildingRole_SetListMarks(game::roles::buildings::CProductionBuildingRole *self, int unused, uint8_t set)
{
    self->SetListMarks(unused, set != 0);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CProductionBuildingRole_ReturnTrueSlot10(game::roles::buildings::CProductionBuildingRole *self)
{
    auto result = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CProductionBuildingRole_ReturnTrueSlot11(game::roles::buildings::CProductionBuildingRole *self)
{
    auto result = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace {
#define SPIRAL_CURSOR_TABLE   0x0066E6ED  /* the spiral of the cell offsets: 4-byte steps, dx at -1 and dy at 0 (signed) */

/* 0x423B60 (thiscall, the vector, the position, the count, the value; ret 0xC): inserts one byte element */
void InsertOneByte(void *vec, void *pos, const void *value)
{
    reinterpret_cast<void (CC_THISCALL *)(void *, void *, uint32_t, const void *)>(0x00423B60u)(vec, pos, 1, value);
}
}

/* 0x436370 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the production building. The base init (0x42A160)
   and active = 1. Then, for each item of the type entry (the count at +0x39, items of 16 bytes from +0x3C), by the item's kind:
   kind 0 creates a pile at the building's point (+0x4C: the low word for x, the high word for y) plus the next cell of the spiral
   (advancing the spiral cursor), adds its id to list A and the item's byte +0x3E to the byte list C; kind 1 creates a pile at the
   object's position plus the item's offsets and adds its id to list B. Each pile gets the object's id (0x41A400); unlike the workshop and
   the work-up building, no pile is hidden here. Then the flag bytes are cleared, the object is registered for the logic update with 2, and slot 22 runs
   when the object is selected. */
void game::roles::buildings::CProductionBuildingRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);
    active = 1;

    const int8_t *spiral = reinterpret_cast<const int8_t *>(SPIRAL_CURSOR_TABLE);
    const uint8_t *tbl = reinterpret_cast<const uint8_t *>(typeEntry);
    int32_t count = static_cast<int8_t>(tbl[0x39]);
    game::simulation::CBuilding *building = static_cast<game::simulation::CBuilding *>(obj);
    for (int32_t i = 0; i < count; ++i) {
        const uint8_t *item = tbl + 16 * i;
        int8_t kind = static_cast<int8_t>(item[0x3F]);
        int32_t x = 0;
        int32_t y = 0;
        if (kind == 0) {
            int32_t point = building->point4C;
            x = static_cast<uint16_t>(point) + spiral[-1];
            y = (point >> 16) + spiral[0];
        } else if (kind == 1) {
            uint32_t rawPos = *reinterpret_cast<const uint32_t *>(&obj->pos);
            x = static_cast<int8_t>(item[0x3C]) + static_cast<int32_t>(static_cast<uint16_t>(rawPos));
            y = static_cast<int8_t>(item[0x3D]) + (static_cast<int32_t>(rawPos) >> 16);
        } else {
            continue;
        }
        int id = game::simulation::CPileManager::Instance()->Create(
            x, y,
            static_cast<uint8_t>(static_cast<int8_t>(item[0x3E])),
            0,
            static_cast<unsigned>(kind),
            0, 0, 0, 0);
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[id];
        GivePileToOwner(pile, obj->id);

        if (kind == 0) {
            InsertOneWord(&byte180, listAEnd, id);
            uint8_t b = item[0x3E];
            InsertOneByte(&byte1A0, listCEnd, &b);
            spiral += 4;
        } else {
            InsertOneWord(&byte190, listBEnd, id);
        }
    }

    workA = 0;
    workB = 0;
    obj->RegisterForLogicUpdate(2);
    if (obj->HasFlag(game::simulation::ObjectFlags::Selected))
        reinterpret_cast<void (CC_THISCALL *)(void *, void *, int)>(VFUNC(this, 22))(this, obj, 0);
}

CC_THISCALL void S4R_CProductionBuildingRole_Slot6(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CProductionBuildingRole_StepAndDraw(game::roles::buildings::CProductionBuildingRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CProductionBuildingRole_NoOpSlot17(game::roles::buildings::CProductionBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CProductionBuildingRole_NoOpSlot23(game::roles::buildings::CProductionBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CProductionBuildingRole_ReturnFourSlot28(game::roles::buildings::CProductionBuildingRole *self)
{
    auto result = self->ReturnFourSlot28();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* CTradingBuildingRole.cpp - CTradingBuildingRole (CTradingBuildingRole.hpp): 0x43B3D0 (slot 2), 0x43B3B0 (slot 0), 0x43CA70 (slot 5),
   0x43C0B0 (slot 7), 0x43C100 (slot 8), 0x4415A0 (slot 11), 0x43C2B0 (slot 14), 0x43C440 (slot 17), 0x43C610 (slot 19),
   0x43B3C0 (slot 10), 0x43B390 (slot 13), 0x441640 (slot 23), 0x43B3A0 (slot 28). Not rebuilt: see the header. */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/piles/CTradePileRole.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/map/CellRecordMap.hpp"
#include "game/tasks/CEntityEvent.hpp"

/* game globals and constants */
#define TRADING_TYPE_ID        GAME_VAR(int, 0x006293E4)                /* the role's type id (slot 0) */
#define TRADING_KIND           0xD                                      /* the kind number of the trading building (slot 28) */

namespace game {
namespace roles {
namespace buildings {

/* 0x43B3D0 (thiscall, one argument: the flags; ret 4): virtual slot 2 */
IBuildingRole *CTradingBuildingRole::ScalarDeleting(unsigned flags)
{
    ((void (CC_THISCALL *)(void *))0x0043B3F0)(this);
    if ((flags & 1u) != 0)
        ((void (CC_CDECL *)(void *))0x005AFEF6)(this);
    return this;
}

/* 0x43B3B0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CTradingBuildingRole::TypeId()
{
    return TRADING_TYPE_ID;
}

/* 0x43CA70 (thiscall, two arguments: the building, the out block; ret 8): virtual slot 5 */
void CTradingBuildingRole::Slot5(game::simulation::CBuilding *building, void *out)
{
    RunBaseStep(building);                                      /* the role's slot 4 on the building */
    StoreBuildingImage(building, out, building->buildingType);  /* 0x586370 with race, type, 1 and the jobs */
    StoreBaseImages(out, building->OwnerPlayer());              /* 0x429930 */

    /* the trade piles: the records of 16 bytes from out + 0x218 */
    uint8_t *cursor = reinterpret_cast<uint8_t *>(out) + 0x218;
    for (uint32_t i = 0; pileIds != nullptr && i < static_cast<uint32_t>(pileEnd - pileIds); ++i) {
        game::simulation::CPile *pile = reinterpret_cast<game::simulation::CPile *const *>(0x00738A4Cu)[pileIds[i]];
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) == 0x10 && *(reinterpret_cast<const uint8_t *>(pile) + 0x49) == 1) {
            pile->WriteImageRecord(reinterpret_cast<int32_t *>(cursor));
            cursor += 0x10;
        }
    }
}

/* 0x43C0B0 (thiscall, one argument: the building; ret 4): virtual slot 7. The footprint index is 83 * race + type, the records
   are 848 bytes (0x350). */
void CTradingBuildingRole::Slot7(game::simulation::CBuilding *building)
{
    const uint32_t index = 83u * building->RaceIndex() + building->buildingType;
    footprint = reinterpret_cast<game::buildings::BuildingFootprint *>(static_cast<uintptr_t>(0x0068CFB0u + 848u * index));
    if (list2AC != nullptr)
        ((void (CC_THISCALL *)(void *, game::simulation::CBuilding *))0x004B16F0)(list2AC, building);
}

/* the tail of slots 8 and 11: the owner's cell, the word for the cell, and the cleanup in the sector of the record */
void CTradingBuildingRole::CleanUpOwnerNeed()
{
    game::simulation::ObjectBase *cellOwner = reinterpret_cast<game::simulation::ObjectBase *const *>(0x00738A4Cu)[ownerId];
    if (cellOwner == nullptr || static_cast<uint8_t>(cellOwner->kind) != static_cast<uint8_t>(game::simulation::ObjectKind::Building))
        cellOwner = nullptr;

    /* CBuilding::CellOfPoint4C, called by address: the owner may be null here, as in the original */
    const int cell = ((int (CC_THISCALL *)(void *))0x00420290)(cellOwner);
    const uint16_t v = GAME_VAR(uint16_t *, 0x00681DFC)[cell];

    /* the record of v: 20 bytes at 0x9040FC, the high word of its first dword is the sector index */
    const uint32_t sectorIndex = reinterpret_cast<const uint32_t *>(0x009040FCu)[5u * v] >> 16;
    game::ecosector::CEcoSector *const sector = reinterpret_cast<game::ecosector::CEcoSector *const *>(0x007798A4u)[sectorIndex];
    sector->CleanUpBuildingNeed(ownerId);
}

/* 0x43C100 (thiscall, no arguments; ret 0): virtual slot 8 */
void CTradingBuildingRole::Slot8()
{
    /* the base slot 8 of IBuildingRole (0x4295A0, not rebuilt) */
    ((void (CC_THISCALL *)(void *))0x004295A0)(this);

    /* the owner's flags (0x1000 unset: 0x43EE50 and 0x43F000 run on the role) */
    game::simulation::ObjectBase *const owner = reinterpret_cast<game::simulation::ObjectBase *const *>(0x00738A4Cu)[ownerId];
    if ((static_cast<uint32_t>(owner->flags) & 0x1000u) == 0) {
        ((void (CC_THISCALL *)(void *))0x0043EE50)(this);
        ((void (CC_THISCALL *)(void *))0x0043F000)(this);
    }

    CleanUpOwnerNeed();
}

/* 0x4415A0 (thiscall, no arguments; ret 0): virtual slot 11, returns true */
bool CTradingBuildingRole::Slot11()
{
    ((void (CC_THISCALL *)(void *))0x00441D30)(this);
    ((void (CC_THISCALL *)(void *))0x0043EE50)(this);
    ((void (CC_THISCALL *)(void *))0x0043F000)(this);
    ((void (CC_THISCALL *)(void *))0x0043F190)(this);

    if (list2AC != nullptr) {
        /* 0x4B1720 (stdcall, one argument; ret 4) gets the owner, or null when it is not a building */
        game::simulation::ObjectBase *owner = reinterpret_cast<game::simulation::ObjectBase *const *>(0x00738A4Cu)[ownerId];
        if (owner == nullptr || static_cast<uint8_t>(owner->kind) != static_cast<uint8_t>(game::simulation::ObjectKind::Building))
            owner = nullptr;
        ((void (CC_STDCALL *)(game::simulation::ObjectBase *))0x004B1720)(owner);
    }

    ((void (CC_THISCALL *)(void *))0x00441960)(this);
    CleanUpOwnerNeed();
    return true;
}

/* 0x43C440 (thiscall, one argument: the index; ret 4): virtual slot 17. The result is that of the second test. */
int CTradingBuildingRole::Slot17(int index)
{
    if (((int (CC_THISCALL *)(void *, int, int))0x004421B0)(this, index, 2) != 0) {
        const int8_t value = static_cast<int8_t>(table180[index]);
        if (value > 0 && value != 100)
            table180[index] = static_cast<uint8_t>(value - 1);
    }
    const int second = ((int (CC_THISCALL *)(void *, int, int))0x004421B0)(this, index, 8);
    if (second != 0)
        --table201[index];
    return second;
}

/* 0x43C2B0 (thiscall, one argument: the key; ret 4): virtual slot 14 */
uint32_t CTradingBuildingRole::Slot14(int key)
{
    if (key < 0 || key >= 0x2B)
        return 0;

    /* the value of the key for the owner's player: CellRecordMap::Find(key, the dword of the player's entry at 0x7D19B4) */
    game::simulation::ObjectBase *const owner = reinterpret_cast<game::simulation::ObjectBase *const *>(0x00738A4Cu)[ownerId];
    const uint32_t playerEntry = reinterpret_cast<const uint32_t *>(0x007D19B4u)[12u * owner->OwnerPlayer()];
    const uint32_t found = game::map::CellRecordMap::Find(static_cast<uint32_t>(key), playerEntry);

    for (int i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *pile = reinterpret_cast<game::simulation::CPile *const *>(0x00738A4Cu)[pileIds[i]];
        if (pile == nullptr || static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        game::roles::IPileRole *const role = pile->role;
        const uint32_t value = reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(pile, 15))(pile);
        if (value == found && reinterpret_cast<game::roles::piles::CTradePileRole *>(role)->Counter() != 0)
            return pileIds[i];
    }
    return 0;
}

/* 0x43C610 (thiscall, two arguments, the first unused; ret 8): virtual slot 19 */
void CTradingBuildingRole::SetTarget(int unused, uint16_t target)
{
    (void)unused;
    targetId = target;
    byte1D = 1;
}

/* 0x43B3C0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CTradingBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x43B390 (thiscall, one argument; ret 4): virtual slot 13 */
int CTradingBuildingRole::ReturnZeroSlot13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x441640 (thiscall, two arguments: the object, then the event; ret 8): virtual slot 23 */
void CTradingBuildingRole::Slot23(game::simulation::ObjectBase *obj, game::tasks::CEntityEvent *ev)
{
    if (ev->event == 9 && ev->data0 == static_cast<int>(word17C)) {
        word17C = 0;
        ((void (CC_THISCALL *)(void *))0x0043EE50)(this);
        ((void (CC_THISCALL *)(void *))0x00441D30)(this);
    }
    obj->RegisterForLogicUpdate(0x0E);
}

/* 0x43B3A0 (thiscall, no arguments; ret 0): virtual slot 28 */
int CTradingBuildingRole::KindSlot28()
{
    return TRADING_KIND;
}

}
}
}

/* the hook thunks end in their own ret N (no tail jump) */
CC_THISCALL game::roles::IBuildingRole *S4R_CTradingBuildingRole_ScalarDeleting(game::roles::buildings::CTradingBuildingRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL int S4R_CTradingBuildingRole_TypeId(game::roles::buildings::CTradingBuildingRole *self)
{
    int r = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CTradingBuildingRole_Slot5(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, void *out)
{
    self->Slot5(building, out);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_Slot7(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building)
{
    self->Slot7(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_Slot8(game::roles::buildings::CTradingBuildingRole *self)
{
    self->Slot8();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CTradingBuildingRole_Slot11(game::roles::buildings::CTradingBuildingRole *self)
{
    bool r = self->Slot11();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL int S4R_CTradingBuildingRole_Slot17(game::roles::buildings::CTradingBuildingRole *self, int index)
{
    int r = self->Slot17(index);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL uint32_t S4R_CTradingBuildingRole_Slot14(game::roles::buildings::CTradingBuildingRole *self, int key)
{
    uint32_t r = self->Slot14(key);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CTradingBuildingRole_SetTarget(game::roles::buildings::CTradingBuildingRole *self, int unused, int target)
{
    self->SetTarget(unused, (uint16_t)target);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CTradingBuildingRole_ReturnTrueSlot10(game::roles::buildings::CTradingBuildingRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL int S4R_CTradingBuildingRole_ReturnZeroSlot13(game::roles::buildings::CTradingBuildingRole *self, int unused)
{
    int r = self->ReturnZeroSlot13(unused);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CTradingBuildingRole_Slot23(game::roles::buildings::CTradingBuildingRole *self, game::simulation::ObjectBase *obj, game::tasks::CEntityEvent *ev)
{
    self->Slot23(obj, ev);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CTradingBuildingRole_KindSlot28(game::roles::buildings::CTradingBuildingRole *self)
{
    int r = self->KindSlot28();
    S4R_NO_TAIL_JUMP();
    return r;
}

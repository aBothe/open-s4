/* CTradingBuildingRole.cpp - CTradingBuildingRole (CTradingBuildingRole.hpp): 0x43B3D0 (slot 2), 0x43B3B0 (slot 0), 0x43CA70 (slot 5),
   0x43C0B0 (slot 7), 0x43C100 (slot 8), 0x4415A0 (slot 11), 0x43C2B0 (slot 14), 0x43C440 (slot 17), 0x43C610 (slot 19),
   0x43B3C0 (slot 10), 0x43B390 (slot 13), 0x441640 (slot 23), 0x43B3A0 (slot 28), 0x43C180 (slot 12), 0x43C6F0 (slot 6),
   0x43C8C0 (slot 3), 0x43D500 (NotifyOwnerList), 0x441750 (NotifyOwnerListPair). Not rebuilt: see the header. */
#include "game/trade/CInternationalTrader.hpp"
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
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "engine/IGfxEngine.hpp"
#include "util/BlockPool.hpp"
#include "util/TSparseMapU8.hpp"
#include "game/map/CellRecordMap.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "engine/IEventEngine.hpp"

/* game globals and constants */
#define TRADING_TYPE_ID        GAME_VAR(int, 0x006293E4)                /* the role's type id (slot 0) */
#define TRADING_KIND           0xD                                      /* the kind number of the trading building (slot 28) */

/* the rebuilt table forwarder 0x4B16D0 (CInputProcessor_Slots.cpp; stdcall, one argument: the player; ret 4) */
uint32_t CC_STDCALL S4R_TableFlagOr1C24(uint32_t index);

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
void game::roles::buildings::CTradingBuildingRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    RunBaseStep(building);                                       /* the role's slot 4 on the building */
    StoreBuildingImage(building, record, building.buildingType);  /* 0x586370 with race, type, 1 and the jobs */
    StoreBaseImages(record, building.Player());              /* 0x429930 */

    /* the trade piles: unlike AddListedRecords, a missing object and a pile of another kind are skipped */
    game::simulation::DrawRecord::PileImage *next = record.piles;
    for (uint32_t i = 0; pileIds != nullptr && i < static_cast<uint32_t>(pileEnd - pileIds); ++i) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(game::simulation::CObjectList::Instance()[pileIds[i]]);
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) == 0x10 && pile->byte49 == 1) {
            pile->WriteImageRecord(next->words);
            ++next;
        }
    }
}

/* 0x43C0B0 (thiscall, one argument: the building; ret 4): virtual slot 7. The footprint index is 83 * race + type, the records
   are 848 bytes (0x350). */
void CTradingBuildingRole::Slot7(game::simulation::CBuilding *building)
{
    const uint32_t index = 83u * static_cast<unsigned>(building->Race()) + building->buildingType;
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
    RefreshTradePiles();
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

/* 0x4421B0 (thiscall, two arguments: the index and the mask; ret 8; not virtual). The signed byte table1D6[index] is and-ed with the
   mask; the result is 1 when it is not zero, else 0. */
int32_t CTradingBuildingRole::TestTable1D6(int32_t index, int32_t mask)
{
    const int32_t masked = static_cast<int32_t>(table1D6[index]) & mask;
    return masked != 0 ? 1 : 0;
}

/* 0x43C440 (thiscall, one argument: the index; ret 4): virtual slot 17. The result is that of the second test. */
int CTradingBuildingRole::Slot17(int index)
{
    if (TestTable1D6(index, 2) != 0) {
        const int8_t value = static_cast<int8_t>(table180[index]);
        if (value > 0 && value != 100)
            table180[index] = static_cast<uint8_t>(value - 1);
    }
    const int second = TestTable1D6(index, 8);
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
    const uint32_t playerEntry = reinterpret_cast<const uint32_t *>(0x007D19B4u)[12u * owner->Player()];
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
        RefreshTradePiles();
    }
    obj->RegisterForLogicUpdate(0x0E);
}

/* 0x43B3A0 (thiscall, no arguments; ret 0): virtual slot 28 */
int CTradingBuildingRole::KindSlot28()
{
    return TRADING_KIND;
}

namespace {

/* the pool of the icon nodes (0xA34540) for slot 12 and slot 3: the guard is bit 0 of the byte at 0xA340FD (the walk of
 * TSparseMapU8 uses 0xA340FC, so the two pools are not initialised by each other). The first free runs the pool init 0x4036E0
 * (perChunk 0x10, debug 0) and the atexit 0x4036C0. */
void FreeIconNodeTrading(util::TSparseMapU8::Node *node)
{
    uint8_t guard = *reinterpret_cast<const uint8_t *>(0x00A340FD);
    if ((guard & 1) == 0) {
        *reinterpret_cast<uint8_t *>(0x00A340FD) = static_cast<uint8_t>(guard | 1);
        /* 0x4036E0 (thiscall, two stack arguments: perChunk 0x10, debug 0; ret 8) */
        ((void (CC_THISCALL *)(void *, int, int))0x004036E0)(reinterpret_cast<void *>(0x00A34540), 0x10, 0);
        /* 0x5B0204 (cdecl atexit) with the pool's dtor 0x4036C0 */
        ((int (CC_CDECL *)(void *))0x005B0204)(reinterpret_cast<void *>(0x004036C0));
    }
    GAME_VAR(util::BlockPool, 0x00A34540).FreeBlock(node);
}

/* the clear of the icon map (0x43C180): the walk over the buckets as in TSparseMapU8 (a node is freed only when another node
 * follows it), then the two counters of the map are cleared */
void ClearIconMapTrading()
{
    util::TSparseMapU8 *map = *reinterpret_cast<util::TSparseMapU8 *const *>(0x00681CECu);
    for (uint32_t i = 0; i < map->bucketCount; ++i) {
        util::TSparseMapU8::Node *bucket = map->bucketsBegin[i];
        if (bucket == nullptr) {
            continue;
        }
        util::TSparseMapU8::Node *node = bucket->next;
        if (node == nullptr) {
            continue;
        }
        while (node->next != nullptr) {
            bucket->next = node->next;
            FreeIconNodeTrading(node);
            node = bucket->next;
        }
    }
    map->field20 = 0;
    map->field24 = 0;
}

}

/* 0x43C180 (thiscall, no arguments; ret 0): virtual slot 12 */
void CTradingBuildingRole::Slot12()
{
    game::simulation::ObjectBase *const owner = game::simulation::CObjectList::Instance()[ownerId];
    if (owner->HasFlag(game::simulation::ObjectFlags::Selected)) {
        if (iconLayerFlag != 0) {
            return;
        }
        /* 0x43CD30 (thiscall, no arguments; ret 0) */
        ((void (CC_THISCALL *)(void *))0x0043CD30)(this);
        iconLayerFlag = 1;
        return;
    }
    if (iconLayerFlag == 0) {
        return;
    }
    engine::IGfxEngine::Current()->EnableIconLayer(false);
    ClearIconMapTrading();
    iconLayerFlag = 0;
}

/* 0x43C6F0 (thiscall, one argument: the building; ret 4): virtual slot 6, the setup of the trading building. The base init, then
 * the run flags (+0x257, nine bytes: the building's owner player is 1), the five tables (+0x180, +0x1AB, +0x1D6, +0x201, +0x22C,
 * 43 bytes each) and the two words (+0x17C, +0x17E) are cleared. Each trade pile record of the footprint (16 bytes, from +0x3C,
 * the count is the byte +0x39) makes a pile at the building's cell plus the record's offsets (0x3C, 0x3D), with the pile manager
 * (0x41B1D0), the owner (0x41A400) and the pile's flag 0x100 cleared when the record's byte +0x41 is 1; the pile id goes to the
 * list at +0x260. Then the building's point (+0x50: y << 16 plus x, from the footprint's test offsets), the role's clear (0x429A30),
 * active = 1, slot 22 of the role with (building, 0) when the flag 0x200 is set, the logic update (0x0E) and the list at +0x2AC
 * (0x4B16F0 with the building) when it is set. */
void CTradingBuildingRole::Slot6(game::simulation::CBuilding *building)
{
    RoleBaseInit(this, building);

    for (int i = 0; i < 9; ++i) {
        run257[i] = (building->Player() == 1) ? 1 : 0;
    }

    for (int k = 0; k < 0x2B; ++k) {
        table180[k] = 0;
        table1AB[k] = 0;
        table1D6[k] = 0;
        table201[k] = 0;
        table22C[k] = 0;
    }

    word17C = 0;
    word17E = 0;

    const game::buildings::BuildingFootprint *const fp = footprint;
    const int32_t width = GAME_VAR(int32_t, 0x006829A8);
    const int32_t cell = static_cast<int32_t>(building->CellIndex());
    for (int j = 0; j < fp->tradePileCount; ++j) {
        /* the record j: the offsets of the cell (+0x3C, +0x3D) and its fields at +0x3F, +0x40, +0x41, +0x44 and +0x48 */
        const uint8_t *const rec = reinterpret_cast<const uint8_t *>(fp) + 0x3C + 16 * j;
        const int32_t x = cell % width + static_cast<int8_t>(rec[0]);
        const int32_t y = cell / width + static_cast<int8_t>(rec[1]);

        /* 0x41B1D0 (the pile manager; thiscall, nine stack arguments): the pile kind 0 and the amount 0 */
        const int pileIndex = S4R_CPileManager_Create(game::simulation::CPileManager::Instance(), x, y, 0, 0,
                                                      static_cast<unsigned>(static_cast<int8_t>(rec[3])),
                                                      static_cast<uint8_t>(rec[4]), static_cast<uint8_t>(rec[5]),
                                                      static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(rec + 8)),
                                                      static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(rec + 12)));
        game::simulation::ObjectBase *const pile = game::simulation::CObjectList::Instance()[pileIndex];
        GivePileToOwner(pile, building->id);
        if (rec[5] == 1) {
            pile->flags = static_cast<game::simulation::ObjectFlags>(static_cast<uint32_t>(pile->flags) & ~0x100u);
        }
        InsertOneWord(reinterpret_cast<uint8_t *>(this) + 0x260, pileEnd, pileIndex);
    }

    /* the building's point: the test offsets of the footprint (+0x2A, +0x2B) from the cell */
    const int32_t testX = cell % width + static_cast<int8_t>(fp->testDx);
    const int32_t testY = cell / width + static_cast<int8_t>(fp->testDy);
    building->point50 = static_cast<int32_t>(static_cast<uint32_t>(testY) << 16) + testX;

    S4R_RoleClearFields429A30(building->role);
    active = 1;

    if (building->HasFlag(game::simulation::ObjectFlags::Selected)) {
        ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int32_t))VFUNC(this, 22))(this, building, 0);
    }

    building->RegisterForLogicUpdate(0x0E);

    if (list2AC != nullptr) {
        /* 0x4B16F0 (thiscall, one argument: the building; ret 4) */
        ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x004B16F0)(list2AC, building);
    }
}

/* 0x43C8C0 (thiscall, one argument: the building; ret 4): virtual slot 3. With the Selected flag of the building, slot 22 runs with
 * (building, 1) and the icon flag is set once through 0x43CD30; otherwise, when the icon flag is set, the icon layer is switched off
 * and the icon map is cleared. Then the role's state (active, +0x04) advances: state 1 becomes 3 when the footprint byte +0x1DE is
 * zero or slot 30 answers true; state 2 becomes 3; state 1, 2 and 3 register the building for the logic update (0x0E), and states 2
 * and 3 clear flag05. The owner's flag 0x1000 runs 0x4B0B10 on the list at +0x2AC (with the owner when it is kind 8, else null) and
 * 0x43ED70 on the building. */
void CTradingBuildingRole::Slot3(game::simulation::CBuilding *building)
{
    if (building->HasFlag(game::simulation::ObjectFlags::Selected)) {
        ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int32_t))VFUNC(this, 22))(this, building, 1);
        if (iconLayerFlag == 0) {
            /* 0x43CD30 (thiscall, no arguments; ret 0) */
            ((void (CC_THISCALL *)(void *))0x0043CD30)(this);
            iconLayerFlag = 1;
        }
    } else if (iconLayerFlag != 0) {
        engine::IGfxEngine::Current()->EnableIconLayer(false);
        ClearIconMapTrading();
        iconLayerFlag = 0;
    }

    switch (active) {
    case 1:
        /* the footprint's byte +0x1DE (the field name is not known) and slot 30 (IBuildingRole::AcquireTarget, rebuilt) */
        if (footprint->pad1DE[0] == 0 ||
            ((uint8_t (CC_THISCALL *)(void *, game::simulation::CBuilding *))VFUNC(this, 30))(this, building) != 0) {
            active = 3;
            flag05 = 0;
        }
        building->RegisterForLogicUpdate(0x0E);
        break;
    case 2:
        flag05 = 0;
        active = 3;
        building->RegisterForLogicUpdate(0x0E);
        break;
    case 3:
        flag05 = 0;
        building->RegisterForLogicUpdate(0x0E);
        break;
    default:
        break;
    }

    game::simulation::ObjectBase *const owner = game::simulation::CObjectList::Instance()[ownerId];
    if (owner->HasFlag(static_cast<game::simulation::ObjectFlags>(0x1000))) {
        if (list2AC != nullptr) {
            game::simulation::ObjectBase *const arg = (static_cast<uint8_t>(owner->kind) == 8) ? owner : nullptr;
            /* 0x4B0B10 (thiscall, one argument; ret 4; the original's list call with the owner) */
            ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x004B0B10)(list2AC, arg);
        }
        /* 0x43ED70 (thiscall, one argument: the building; ret 4) */
        ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x0043ED70)(this, building);
    }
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

CC_THISCALL void S4R_CTradingBuildingRole_StepAndDraw(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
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

CC_THISCALL int32_t S4R_CTradingBuildingRole_TestTable1D6(game::roles::buildings::CTradingBuildingRole *self, int32_t index, int32_t mask)
{
    const int32_t result = self->TestTable1D6(index, mask);
    S4R_NO_TAIL_JUMP();
    return result;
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

CC_THISCALL void S4R_CTradingBuildingRole_Slot12(game::roles::buildings::CTradingBuildingRole *self)
{
    self->Slot12();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_Slot6(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building)
{
    self->Slot6(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_Slot3(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building)
{
    self->Slot3(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CTradingBuildingRole_KindSlot28(game::roles::buildings::CTradingBuildingRole *self)
{
    int r = self->KindSlot28();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* the count of a uint16 list as the original computes it: 0 for a null begin, else (end - begin) shifted right by one (signed) */
static uint32_t TradingListCount(const uint16_t *begin, const uint16_t *end)
{
    if (begin == nullptr)
        return 0;
    const int32_t bytes = static_cast<int32_t>(reinterpret_cast<uintptr_t>(end) - reinterpret_cast<uintptr_t>(begin));
    return static_cast<uint32_t>(bytes >> 1);
}

/* 0x4261D0 (thiscall on the table at 0x6E4F80; three stack arguments: the player, the word, the mode; ret 0xC): a value of the
   building table. Slot 22 stores its low byte. The mode is the last argument, as the original pushes it first. */
static uint32_t BuildingTableValue(uint32_t player, uint32_t word, uint32_t mode)
{
    return ((uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x004261D0)(reinterpret_cast<void *>(0x006E4F80), player, word, mode);
}

/* 0x43D800 (thiscall, two arguments: the object and the flag, of which only the low byte counts; ret 8): virtual slot 22. The
   original's EH frame (fs:[0], the unwind of a local CEvn_Event) is NOT reproduced: its FuncInfo (0x60F440) has no try blocks,
   and the normal path calls no destructor. The struct at 0x794660 is cleared by 0x4A95A0 first (its size is read from its vtable).
   The table values come from 0x4261D0 with the type as the word. For the type 0x20 the byte1D and, when it is set, the
   footprint's byte 0x1DE are kept; for the type 0x21 the footprint byte is cleared. The pairs at 0x794674 (byte +0 = slot 15,
   byte +1 = slot 10) are the trade piles' values, the pairs untouched for a pile whose slot 10 is zero. The event is 0x25C
   (flag set) or 0x25A, with the lParam 0x794660. */
void game::roles::buildings::CTradingBuildingRole::Slot22(game::simulation::ObjectBase *object, uint8_t flag)
{
    ((void (CC_THISCALL *)(void *))0x004A95A0)(reinterpret_cast<void *>(0x00794660));
    GAME_VAR(uint32_t, 0x00794664) = 5;
    GAME_VAR(uint8_t, 0x00794669) = static_cast<uint8_t>(object->Race());

    const uint16_t type = object->type;
    const uint32_t player = static_cast<uint32_t>(object->Player());
    if (type == 0x20 || type == 0x21) {
        GAME_VAR(uint8_t, 0x00794668) = static_cast<uint8_t>(type);
        GAME_VAR(uint8_t, 0x0079466B) = 1;
        GAME_VAR(uint8_t, 0x0079466D) = 0;
        GAME_VAR(uint8_t, 0x0079466C) = object->HasFlag(game::simulation::ObjectFlags::Bit12) ? 1 : 0;
        GAME_VAR(uint8_t, 0x0079466F) = static_cast<uint8_t>(BuildingTableValue(player, type, 0));
        GAME_VAR(uint8_t, 0x00794670) = static_cast<uint8_t>(BuildingTableValue(player, type, 1));
    }
    if (type == 0x20) {
        GAME_VAR(uint8_t, 0x0079466A) = byte1D;
        if (byte1D != 0)
            GAME_VAR(uint8_t, 0x00794671) = footprint->pad1DE[0];
    } else if (type == 0x21) {
        GAME_VAR(uint8_t, 0x00794671) = 0;
    }

    /* the trade piles (the ids at +0x264 to +0x268): slot 10 of a pile is the test; both values are kept in the pairs */
    uint8_t *const pairs = reinterpret_cast<uint8_t *>(0x00794674);
    for (uint32_t i = 0; pileIds != nullptr && i < TradingListCount(pileIds, pileEnd); ++i) {
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[pileIds[i]];
        if (((uint32_t (CC_THISCALL *)(void *))VFUNC(pile, 10))(pile) == 0)
            continue;
        pairs[2 * i + 1] = static_cast<uint8_t>(((uint32_t (CC_THISCALL *)(void *))VFUNC(pile, 10))(pile));
        pairs[2 * i] = static_cast<uint8_t>(((uint32_t (CC_THISCALL *)(void *))VFUNC(pile, 15))(pile));
    }

    /* the event: 0x25C with the flag (its low byte), else 0x25A; the lParam is the address 0x794660; wParam 0 */
    const unsigned eventType = (flag != 0) ? 0x25Cu : 0x25Au;
    engine::CEvn_Event event(eventType, 0, 0x00794660u);
    engine::IEventEngine::Current()->SendAMessage(event);
}

namespace {

/* 0x41CB60 (thiscall, no arguments; ret 0): CTradePileRole::State, the dword at +8 of the pile's role (called by address) */
int32_t PileRoleState(void *role)
{
    return ((int32_t (CC_THISCALL *)(void *))0x0041CB60)(role);
}

}

/* 0x441D30 (thiscall, no arguments; ret 0; not virtual). The name is a guess. Nothing runs while word17E is zero. Otherwise
   0x43F190, 0x43EE50 and 0x43F000 run on the role, word17E is cleared, 0x43CD30 runs on the role, and the owner's cell cleanup runs
   (the tail of slots 8 and 11, CleanUpOwnerNeed). Then for each trade pile id of pileIds (read again at every step) while the
   footprint's count (signed byte +0x39) is above the step: the pile object is kept only when it is of kind 0x10, else it is null,
   and its role (+0x58) is read from it. When 0x41CB60 gives 3, 0x41A790 (the pile's task lists) runs on the pile. Then, when the
   state is 3, 4 or 5 (each test calls 0x41CB60 again, as the original does), the pile's slot 10 gives 1 (above zero) or 0 for
   0x41CAC0 on the role, the pile's slot 15 value is the index for 0x442190 with mask 8 and then mask 4 (table1D6 loses those bits),
   table201 and table22C at the index become 0 and field2B0 becomes 0.
   Bug of the original kept: a pile id that is not a kind 0x10 object gives a null pile, and its role is read from address 0x58 (a crash).
   The eax left at the ret is not reproduced: the callers in the exe (0x43E3C0 and 0x4B0F5B) are not checked for a read of eax. */
void game::roles::buildings::CTradingBuildingRole::RefreshTradePiles()
{
    if (word17E == 0)
        return;

    ((void (CC_THISCALL *)(void *))0x0043F190)(this);
    ((void (CC_THISCALL *)(void *))0x0043EE50)(this);
    ((void (CC_THISCALL *)(void *))0x0043F000)(this);
    word17E = 0;
    ((void (CC_THISCALL *)(void *))0x0043CD30)(this);
    CleanUpOwnerNeed();

    if (static_cast<int8_t>(footprint->tradePileCount) <= 0)
        return;

    int32_t i = 0;
    do {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(game::simulation::CObjectList::Instance()[pileIds[i]]);
        if (pile == nullptr || static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        void *const role = pile->role;

        if (PileRoleState(role) == 3)
            ((void (CC_THISCALL *)(void *))0x0041A790)(pile);

        if (PileRoleState(role) == 3 || PileRoleState(role) == 4 || PileRoleState(role) == 5) {
            const int32_t slot10 = ((int32_t (CC_THISCALL *)(void *))VFUNC(pile, 10))(pile);
            ((void (CC_THISCALL *)(void *, uint32_t))0x0041CAC0)(role, slot10 > 0 ? 1u : 0u);

            const uint32_t value = ((uint32_t (CC_THISCALL *)(void *))VFUNC(pile, 15))(pile);
            ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))0x00442190)(this, value, 8u);
            ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))0x00442190)(this, value, 4u);
            table201[value] = 0;
            table22C[value] = 0;
            field2B0 = 0;
        }
        ++i;
    } while (i < static_cast<int32_t>(static_cast<int8_t>(footprint->tradePileCount)));
}

/* 0x43D500 (thiscall, one argument: the value; ret 4; not virtual). The owner is the object of ownerId; it must be a building and the
   list at +0x2AC must be set. Then 0x4B1680 runs on the list with (the owner's player, the value). The list's name is not known. */
void game::roles::buildings::CTradingBuildingRole::NotifyOwnerList(uint32_t value)
{
    if (list2AC == nullptr)
        return;
    game::simulation::ObjectBase *const owner = game::simulation::CObjectList::Instance()[ownerId];
    if (owner == nullptr || static_cast<uint8_t>(owner->kind) != static_cast<uint8_t>(game::simulation::ObjectKind::Building))
        return;
    game::trade::CInternationalTrader::ToggleFlag(static_cast<uint32_t>(owner->Player()), value);
}

/* 0x441750 (thiscall, two arguments: a, b; ret 8; not virtual). The same owner and list test as NotifyOwnerList. 0x4B1660 runs on the
   list with (the owner's player, a, b). The list is read again for 0x4B16D0 (list, player) after that call, as the original does; when
   it answers false (al = 0), 0x441D30 runs on the role. Then the owner gets RegisterForLogicUpdate(1) (0x470C70, rebuilt). */
void game::roles::buildings::CTradingBuildingRole::NotifyOwnerListPair(uint32_t a, uint32_t b)
{
    if (list2AC == nullptr)
        return;
    game::simulation::ObjectBase *const owner = game::simulation::CObjectList::Instance()[ownerId];
    if (owner == nullptr || static_cast<uint8_t>(owner->kind) != static_cast<uint8_t>(game::simulation::ObjectKind::Building))
        return;
    const uint32_t player = static_cast<uint32_t>(owner->Player());
    game::trade::CInternationalTrader::SetFlag(player, a, static_cast<uint8_t>(b));
    if (static_cast<uint8_t>(S4R_TableFlagOr1C24(player)) == 0)
        RefreshTradePiles();
    owner->RegisterForLogicUpdate(1);
}

/* 0x43BB40 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump (see the header). The tables are
   43 signed bytes each (movsx in the original), the run at +0x257 is 8 bytes written as bools. */
void game::roles::buildings::CTradingBuildingRole::Dump(msvc6::OStream &os)
{
    game::roles::IBuildingRole::Dump(os);
    os << ' '; os << 4u; os << ' ';
    os << ' '; os << word17C; os << ' ';
    os << ' '; os << 1u; os << ' ';
    os << ' '; os << 0x2Bu; os << ' ';
    for (int i = 0; i < 0x2B; ++i) {
        os << ' '; os << static_cast<int>(static_cast<int8_t>(table180[i])); os << ' ';
    }
    os << ' '; os << 1u; os << ' ';
    os << ' '; os << 0x2Bu; os << ' ';
    for (int i = 0; i < 0x2B; ++i) {
        os << ' '; os << static_cast<int>(static_cast<int8_t>(table1AB[i])); os << ' ';
    }
    for (int k = 0; k < 8; ++k) {
        os << ' '; os.OutBoolByte(run257[k]); os << ' ';
    }
    os << ' '; os << 1u; os << ' ';
    os << ' '; os << 0x2Bu; os << ' ';
    for (int i = 0; i < 0x2B; ++i) {
        os << ' '; os << static_cast<int>(static_cast<int8_t>(table1D6[i])); os << ' ';
    }
    const uint32_t pileCount = TradingListCount(pileIds, pileEnd);
    os << ' '; os << static_cast<unsigned>(pileCount); os << ' ';
    for (uint32_t i = 0; i < pileCount; ++i) {
        os << ' '; os << pileIds[i]; os << ' ';
    }
    os << ' '; os << static_cast<int>(field274); os << ' ';
    os << ' '; os << static_cast<int>(field278); os << ' ';
    os << ' '; os.OutBoolByte(flag27C); os << ' ';
    os << ' '; os.OutBoolByte(flag27D); os << ' ';
    os << ' '; os << static_cast<int>(field280); os << ' ';
    os << ' '; os << static_cast<int>(field284); os << ' ';
    os << ' '; os.OutBoolByte(flag288); os << ' ';
    os << ' '; os.OutBoolByte(flag289); os << ' ';
    os << ' '; os << static_cast<int>(field28C); os << ' ';
    os << ' '; os << static_cast<int>(field290); os << ' ';
    os << ' '; os.OutBoolByte(flag294); os << ' ';
    os << ' '; os.OutBoolByte(flag295); os << ' ';
    os << ' '; os << static_cast<int>(field298); os << ' ';
    /* the 12-byte entries: the count is the signed difference divided by 12, 0 for a null begin */
    uint32_t entryCount = 0;
    if (entries2A0 != nullptr)
        entryCount = static_cast<uint32_t>(static_cast<int32_t>(reinterpret_cast<uintptr_t>(entries2A4) - reinterpret_cast<uintptr_t>(entries2A0)) / 12);
    os << ' '; os << static_cast<unsigned>(entryCount); os << ' ';
    for (uint32_t i = 0; i < entryCount; ++i) {
        os << ' '; os << static_cast<int>(entries2A0[i].dword0); os << ' ';
        os << ' '; os << static_cast<int>(entries2A0[i].dword4); os << ' ';
        os << ' '; os.OutBoolByte(entries2A0[i].flag8); os << ' ';
    }
    os << ' '; os << word17E; os << ' ';
    os << ' '; os << 1u; os << ' ';
    os << ' '; os << 0x2Bu; os << ' ';
    for (int i = 0; i < 0x2B; ++i) {
        os << ' '; os << static_cast<int>(static_cast<int8_t>(table201[i])); os << ' ';
    }
    os << ' '; os << 1u; os << ' ';
    os << ' '; os << 0x2Bu; os << ' ';
    for (int i = 0; i < 0x2B; ++i) {
        os << ' '; os << static_cast<int>(static_cast<int8_t>(table22C[i])); os << ' ';
    }
    os << ' '; os << static_cast<int>(field2B0); os << ' ';
}

void CC_THISCALL S4R_CTradingBuildingRole_Dump(game::roles::buildings::CTradingBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x43D800 (thiscall, two arguments: the object and the flag; ret 8): the thunk of CTradingBuildingRole::Slot22 (virtual slot 22) */
void CC_THISCALL S4R_CTradingBuildingRole_Slot22(game::roles::buildings::CTradingBuildingRole *self, game::simulation::ObjectBase *object, int32_t flag)
{
    self->Slot22(object, static_cast<uint8_t>(flag));
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_NotifyOwnerList(game::roles::buildings::CTradingBuildingRole *self, uint32_t value)
{
    self->NotifyOwnerList(value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_NotifyOwnerListPair(game::roles::buildings::CTradingBuildingRole *self, uint32_t a, uint32_t b)
{
    self->NotifyOwnerListPair(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_RefreshTradePiles(game::roles::buildings::CTradingBuildingRole *self)
{
    self->RefreshTradePiles();
    S4R_NO_TAIL_JUMP();
}

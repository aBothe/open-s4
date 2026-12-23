/* CTradingBuildingRole.cpp - CTradingBuildingRole (CTradingBuildingRole.hpp): 0x43B3D0 (slot 2), 0x43B3B0 (slot 0), 0x43CA70 (slot 5),
   0x43C0B0 (slot 7), 0x43C100 (slot 8), 0x4415A0 (slot 11), 0x43C2B0 (slot 14), 0x43C440 (slot 17), 0x43C610 (slot 19),
   0x43B3C0 (slot 10), 0x43B390 (slot 13), 0x441640 (slot 23), 0x43B3A0 (slot 28), 0x43C180 (slot 12), 0x43C6F0 (slot 6),
   0x43C8C0 (slot 3), 0x43D500 (NotifyOwnerList), 0x441750 (NotifyOwnerListPair), 0x43FBB0 (ClearShipTarget), 0x440DF0
   (RouteCartGoods), 0x4405A0 (ClearDonkeyTarget), 0x43EA00 (IsDispatchDue), 0x43E230 (SumCountersForIndex), 0x441690
   (ChooseOwnerAction), 0x441430 (SumTradeAmounts). Not rebuilt: see the header. */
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
#include "game/astar/AStarTiling.hpp"
#include "game/objects/CCart.hpp"
#include "game/objects/CTransportShip.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/simulation/ObjectByteFields.hpp"
#include "game/tasks/KeyPairList.hpp"
#include "game/tasks/TaskOwnerFields.hpp"

/* game globals and constants */
#define TRADING_TYPE_ID        GAME_VAR(int, 0x006293E4)                /* the role's type id (slot 0) */
#define TRADING_KIND           0xD                                      /* the kind number of the trading building (slot 28) */

/* the rebuilt table forwarder 0x4B16D0 (CInputProcessor_Slots.cpp; stdcall, one argument: the player; ret 4) */
uint32_t CC_STDCALL S4R_TableFlagOr1C24(uint32_t index);
/* the rebuilt compare 0x4B17F0 (CInputProcessor_Slots.cpp; stdcall, two arguments: the owner id, the word; ret 8) */
uint32_t CC_STDCALL S4R_CompareObjectsGrid4B17F0(uint32_t id1, uint32_t id2);
/* the rebuilt sum of the matched slots 0x43DEE0 (CInputProcessor_Slots.cpp; thiscall, one argument: the index; ret 4) */
uint32_t CC_THISCALL S4R_SumMatchedSlots43DEE0(void *self, int32_t index);
/* the rebuilt ArmTask 0x440920 (game/tasks/ArmTask.hpp; thiscall, three stack arguments; ret 0xC; bool) */
CC_THISCALL bool S4R_ArmTask(void *self, void *target, void *second, unsigned flag);
/* the rebuilt KeyPairCount 0x43D330 (game/tasks/KeyPairCount.hpp; thiscall, two stack arguments: the value, the flag; ret 8) */
CC_THISCALL int32_t S4R_KeyPairCount(void *self, unsigned value, unsigned flag);
/* the rebuilt AINode::KindLink 0x49A9A0 (CAIShaman.hpp; thiscall, one stack argument, the kind; ret 4; the word of the node's link table) */
uint16_t CC_THISCALL S4R_AINode_KindLink(void *node, uint32_t kind);
/* the rebuilt ObjectTaskArm helpers 0x4401A0 and 0x440B30 (game/tasks/ObjectTaskArm.hpp; thiscall, one object argument; ret 4) */
CC_THISCALL uint32_t S4R_ObjectTaskArm_CellObjectIdOf(void *unused, void *object);
CC_THISCALL uint32_t S4R_ObjectTaskArm_PendingOrCellIdFour(void *self, void *object);

/* the object of an id in the object table (0x738A4C: an array of object pointers indexed by the id) */
static game::simulation::ObjectBase *TradingObjectAt(uint32_t id)
{
    return reinterpret_cast<game::simulation::ObjectBase *const *>(0x00738A4Cu)[id];
}

/* the kind byte (+0x0A) of an object, read as the original reads it (a null object crashes here, as in the original) */
static uint8_t TradingKindOf(const game::simulation::ObjectBase *obj)
{
    return static_cast<uint8_t>(obj->kind);
}

/* a field of an object at a byte offset; the offsets past the ObjectBase header (+0x4C, +0x50, +0x64, +0xBD) are read raw, as the
   original reads them; a null base reads the address of the offset, as the original does */
template <typename T>
static T TradingFieldAt(const void *base, uintptr_t offset)
{
    return *reinterpret_cast<const T *>(static_cast<const uint8_t *>(base) + offset);
}

namespace game {
namespace roles {
namespace buildings {

/* 0x43B3D0 (thiscall, one argument: the flags; ret 4): virtual slot 2 */
IBuildingRole *CTradingBuildingRole::ScalarDeleting(unsigned flags)
{
    ReleaseOwnedBlocks();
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
        SweepEntriesA();
        SweepEntriesB();
    }

    CleanUpOwnerNeed();
}

/* 0x4415A0 (thiscall, no arguments; ret 0): virtual slot 11, returns true */
bool CTradingBuildingRole::Slot11()
{
    RefreshTradePiles();
    SweepEntriesA();
    SweepEntriesB();
    ProbeTradeTargets();

    if (list2AC != nullptr) {
        /* 0x4B1720 (stdcall, one argument; ret 4) gets the owner, or null when it is not a building */
        game::simulation::ObjectBase *owner = reinterpret_cast<game::simulation::ObjectBase *const *>(0x00738A4Cu)[ownerId];
        if (owner == nullptr || static_cast<uint8_t>(owner->kind) != static_cast<uint8_t>(game::simulation::ObjectKind::Building))
            owner = nullptr;
        ((void (CC_STDCALL *)(game::simulation::ObjectBase *))0x004B1720)(owner);
    }

    ClearTargetLinks();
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
        SweepEntriesA();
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
        DrawIconLinks();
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
            DrawIconLinks();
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
        SweepTargetsForBuilding(building);
    }
}

/* 0x43CD10 (thiscall, one argument: the flag, its low byte; ret 4; not virtual): word17E when the flag is nonzero, else word17C. */
uint16_t CTradingBuildingRole::PickTargetWord(uint8_t flag)
{
    return flag != 0 ? word17E : word17C;
}

/* 0x43C510 (thiscall, one argument: the kind; ret 4; not virtual). See the header. The loop body runs once per pile id, and the
   count is read from the footprint again after each pile, as the original does. */
int32_t CTradingBuildingRole::KindShortfall(int32_t kind)
{
    if (kind < 0 || kind >= 0x2B)
        return 0;

    /* the owner player's dword of 0x7D19B4 (12 dwords per player), the value the piles are matched with */
    game::simulation::ObjectBase *const owner = TradingObjectAt(ownerId);
    const uint32_t playerEntry = reinterpret_cast<const uint32_t *>(0x007D19B4u)[12u * owner->Player()];
    const uint32_t found = game::map::CellRecordMap::Find(static_cast<uint32_t>(kind), playerEntry);

    if (static_cast<int8_t>(footprint->tradePileCount) <= 0)
        return 0;

    uint32_t sum = 0;
    int32_t i = 0;
    do {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        /* a null pile reads its vptr here and faults, as the original does */
        game::roles::IPileRole *const role = pile->role;
        const uint32_t value = reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(pile, 15))(pile);
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(role);
        if (value == found) {
            sum += 8u - tradeRole->Counter();
            /* virtual slot 10 of the pile (its meaning is not named) */
            sum -= reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(pile, 10))(pile);
            sum -= pile->byte47;
        }
        const uint32_t state = tradeRole->State();
        if (state == 0 || state == 5)
            sum += 8u;
        ++i;
    } while (i < static_cast<int8_t>(footprint->tradePileCount));

    return static_cast<int32_t>(sum);
}

/* 0x43E870 (thiscall, two arguments: the building, the flag; ret 8; answers al; not virtual). See the header. */
uint8_t CTradingBuildingRole::HasTradeTarget(game::simulation::CBuilding *building, uint32_t flag)
{
    if (building == nullptr)
        return 0;
    game::simulation::ObjectBase *target = TradingObjectAt((static_cast<uint8_t>(flag) == 0) ? word17C : word17E);
    if (target == nullptr || TradingKindOf(target) != 8)
        return 0;
    const uint32_t targetType = TradingFieldAt<uint16_t>(target, 0x0C);
    const uint32_t buildingType = static_cast<uint32_t>(building->type);
    if (targetType == 0x20) {
        if (buildingType == 0x20)
            return S4R_KeyPairCount(this, 1, flag) != 0 ? 1 : 0;
        if (buildingType != 0x21)
            return 0;
    } else if (targetType != 0x21 && buildingType != 0x21) {
        return 0;
    }
    if (S4R_KeyPairCount(this, 3, flag) != 0)
        return 1;
    if (S4R_KeyPairCount(this, 2, flag) != 0)
        return 1;
    return 0;
}

/* 0x43E750 (thiscall, two arguments: the building, the flag; ret 8; not virtual). See the header. The original's al is 1 on success and a
   stack byte otherwise; both exits are the end of the function, and its callers do not read al, so the port returns void. The EH frame
   of the callees (0x43F450, 0x43FF90, 0x440920 is rebuilt) is not reproduced here: they are only called. */
void CTradingBuildingRole::TryTradeTarget(game::simulation::CBuilding *building, uint32_t flag)
{
    const int32_t n1 = SumTradeAmounts(static_cast<uint8_t>(flag));
    if (n1 <= 0)
        return;
    if (static_cast<uint8_t>(flag) == 0) {
        int32_t total = 0;
        for (int32_t i = 0; i < 0x2B; ++i)
            total += static_cast<int8_t>(table1AB[i]);
        if (total <= 0)
            return;
    }
    const uint16_t picked = PickTargetWord(static_cast<uint8_t>(flag));
    if (picked == 0)
        return;
    game::simulation::ObjectBase *target = TradingObjectAt(picked);
    if (target == nullptr || TradingKindOf(target) != 8)
        target = nullptr;
    const uint32_t targetType = TradingFieldAt<uint16_t>(target, 0x0C);
    const uint32_t buildingType = static_cast<uint32_t>(building->type);
    if (targetType == 0x20 && buildingType == 0x20) {
        ((uint8_t (CC_THISCALL *)(void *, void *, void *, uint32_t))0x0043F450)(this, building, target, flag);
        return;
    }
    if (targetType != 0x21 && buildingType != 0x21)
        return;
    if (static_cast<uint8_t>(flag) != 0) {
        ((uint8_t (CC_THISCALL *)(void *, void *, void *, uint32_t))0x0043FF90)(this, building, target, flag);
        return;
    }
    const int32_t n2 = SumTradeAmounts(0);
    if (n2 == 0)
        return;
    if (n2 > 0x10) {
        if (S4R_ArmTask(this, building, target, 0))
            return;
        if (S4R_KeyPairCount(this, 3, 0) != 0)
            return;
        ((uint8_t (CC_THISCALL *)(void *, void *, void *, uint32_t))0x0043FF90)(this, building, target, 0);
        return;
    }
    if (((uint8_t (CC_THISCALL *)(void *, void *, void *, uint32_t))0x0043FF90)(this, building, target, 0) != 0)
        return;
    S4R_ArmTask(this, building, target, 0);
}

/* 0x43E3D0 (thiscall, no arguments; ret 0; not virtual). See the header. The eax of the original is kept (the caller returns it). The
   role is read before the first call of each pile, as the original loads it into edi first. */
uint32_t CTradingBuildingRole::UpdatePileStates()
{
    game::simulation::ObjectBase *const owner = TradingObjectAt(ownerId);
    if (owner == nullptr)
        return 0;
    const uint32_t ownerPointer = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(owner));
    if (TradingKindOf(owner) != 8)
        return ownerPointer;
    const uint8_t pileCountByte = static_cast<uint8_t>(footprint->tradePileCount);
    if (static_cast<int8_t>(pileCountByte) <= 0)
        return (ownerPointer & ~0xFFu) | pileCountByte;

    uint32_t eaxLeft = 0;
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        game::roles::piles::CTradePileRole *const role = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);

        /* virtual slot 10 of the pile: 0 means the pile has no work */
        if (reinterpret_cast<int32_t (CC_THISCALL *)(void *)>(VFUNC(pile, 10))(pile) == 0) {
            if (role->State() == 2) {
                role->SetState(0);
                pile->RegisterForLogicUpdate(1);
                pile->pileKind = 0;
            }
        }
        if (role->State() == 0) {
            const int32_t slot10 = reinterpret_cast<int32_t (CC_THISCALL *)(void *)>(VFUNC(pile, 10))(pile);
            if (slot10 > 0 && word17E == 0)
                role->SetState(2);
        }
        const uint32_t slot10Again = reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(pile, 10))(pile);
        if (slot10Again == 0) {
            eaxLeft = 0;
        } else {
            const uint32_t slot15 = reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(pile, 15))(pile);
            if (table1AB[static_cast<int32_t>(slot15)] != 0) {
                eaxLeft = slot15;
            } else {
                const uint32_t state = role->State();
                if (state == 1) {
                    role->SetState(2);
                    pile->RegisterForLogicUpdate(1);
                    /* eax after RegisterForLogicUpdate is the dword it stored at +0x30 */
                    eaxLeft = static_cast<uint32_t>(pile->LogicUpdateSlot());
                } else {
                    eaxLeft = state;
                }
            }
        }
    }
    return eaxLeft;
}

/* 0x43E160 (thiscall, two arguments: the index, the flag (a byte); ret 8; not virtual). See the header. The count is re-read from the
   footprint on every test, as the original does. A null pile reads address 0x58 in the original; here it is the same pile-null idiom as
   the other trade loops (a null pile is not expected: pileIds only hold piles). */
int32_t CTradingBuildingRole::CountPilesForIndex(int32_t index, uint8_t flag)
{
    if (index < 0 || index >= 0x2B)
        return 0;
    if (table180[index] == 0 && table201[index] == 0)
        return 0;

    int32_t sum = 0;
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        const uint32_t state = tradeRole->State();
        const bool stateOk = (flag != 0) ? (state == 3) : (state == 1);
        if (!stateOk)
            continue;
        /* virtual slot 15 of the pile is the index it serves */
        const uint32_t value = reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(pile, 15))(pile);
        if (static_cast<int32_t>(value) == index)
            sum += pile->byte47;
    }
    return sum;
}

/* 0x43E230 (thiscall, two arguments: the index, the flag (a byte); ret 8; not virtual). See the header. Like CountPilesForIndex, with the
   role's Counter() in place of the pile's byte +0x47, and without the table test. */
int32_t CTradingBuildingRole::SumCountersForIndex(int32_t index, uint8_t flag)
{
    if (index < 0 || index >= 0x2B)
        return 0;

    int32_t sum = 0;
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        /* the role is read first; a null pile reads address 0x58, as the original does */
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        const uint32_t state = tradeRole->State();
        const bool stateOk = (flag != 0) ? (state == 3) : (state == 1);
        if (!stateOk)
            continue;
        /* virtual slot 15 of the pile is the index it serves */
        const uint32_t value = reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(pile, 15))(pile);
        if (static_cast<int32_t>(value) == index)
            sum += static_cast<int32_t>(tradeRole->Counter());
    }
    return sum;
}

/* 0x43EA00 (thiscall, no arguments; ret 0; not virtual; answers al). See the header. The carriers: the ship of field278 (kind 2 or 4; the
   raw test 0x468710 of the ship answers true: 1), the donkey of field284 (kind 1; its task at +0x64; the raw test 0x448CB0 of the task
   answers true: 1) or the cart of field290 (kind 2 or 4; AllGoodsSlotsFull: 1; a missing cart clears field290 and flag294 and answers 0).
   The byte that picks the word of the piles is the ship's +0xBD, the task's +0x68 or the cart's +0x13D (read before its test, as the
   original does): word17E when it is nonzero, else word17C. Field278 with a null or other-kind object leaves the ship null, and the
   word is word17C. The branch on flag288 (the donkey) comes before the branch on flag294 (the cart), and flag294 is set whenever the cart
   branch is reached (both zero answers 0 at once). A footprint with no piles (a signed count of 0 or less) answers 1. Each pile: slot 15
   gives the index, its role must be in state 1, and table1D6 and table1AB must be nonzero at the index. Then the carrier test (flag27C: the
   ship with 0x468670 (raw, index); else flag288: the donkey's task with 0x448C10 (raw, index); else flag294: the cart's CanAcceptGoods),
   then 0x43E710 (raw; the word and the index; ecx not used) must be nonzero. Then the pile's slot 10 and byte +0x47 are added, and when
   Counter() is nonzero the pile's sector (its cell word, 0x681DFC, and the record at 0x9040FC) gives a link word (AINode::KindLink with
   slot 15); when that word is not less than the Counter() the Counter() is added. The answer is true when the sum is zero. The name is a
   guess. The EH frame of the original: none (no try block). */
bool CTradingBuildingRole::IsDispatchDue()
{
    game::simulation::ObjectBase *ship = nullptr;
    game::simulation::ObjectBase *cart = nullptr;
    uint32_t word = 0;

    if (flag27C != 0) {
        game::simulation::ObjectBase *const obj = TradingObjectAt(static_cast<uint32_t>(field278));
        if (obj != nullptr && (TradingKindOf(obj) == 2 || TradingKindOf(obj) == 4)) {
            ship = obj;
            const uint8_t flagBD = TradingFieldAt<uint8_t>(obj, 0xBD);
            /* 0x468710 (thiscall, no arguments; ret 0; not rebuilt): true when the ship's record list has room */
            if (((uint8_t (CC_THISCALL *)(void *))0x00468710)(obj) != 0)
                return true;
            word = (flagBD != 0) ? word17E : word17C;
        } else {
            word = word17C;
        }
    } else {
        if (flag288 == 0 && flag294 == 0)
            return false;
        if (flag288 != 0) {
            game::simulation::ObjectBase *donkey = TradingObjectAt(static_cast<uint32_t>(field284));
            if (donkey == nullptr || TradingKindOf(donkey) != 1)
                donkey = nullptr;
            void *const task = TradingFieldAt<void *>(donkey, 0x64);
            const uint8_t flag68 = TradingFieldAt<uint8_t>(task, 0x68);
            /* 0x448CB0 (thiscall, no arguments; ret 0; not rebuilt): the task's test */
            if (((uint8_t (CC_THISCALL *)(void *))0x00448CB0)(task) != 0)
                return true;
            word = (flag68 != 0) ? word17E : word17C;
        } else {
            /* flag294 is set here: the branch with both flags zero answered above */
            game::simulation::ObjectBase *const obj = TradingObjectAt(static_cast<uint32_t>(field290));
            if (obj == nullptr || (TradingKindOf(obj) != 2 && TradingKindOf(obj) != 4)) {
                field290 = 0;
                flag294 = 0;
                return false;
            }
            cart = obj;
            const uint8_t flag13D = reinterpret_cast<game::simulation::CCart *>(obj)->flag13D;
            if (reinterpret_cast<game::simulation::CCart *>(obj)->AllGoodsSlotsFull())
                return true;
            word = (flag13D != 0) ? word17E : word17C;
        }
    }

    /* 0x43EA98: a footprint without piles answers 1 (the signed count is read again in the loop, as the original does) */
    if (static_cast<int8_t>(footprint->tradePileCount) <= 0)
        return true;

    uint32_t sum = 0;
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        /* slot 15 (the index), then the role (+0x58), which the original reads after that call */
        const int32_t value = static_cast<int32_t>(reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(pile, 15))(pile));
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        if (tradeRole->State() != 1)
            continue;
        if (table1D6[value] == 0 || table1AB[value] == 0)
            continue;

        /* the carrier test, with the flags read again here as the original does (the ship, the donkey or the cart) */
        bool carrierOk = true;
        if (flag27C != 0) {
            if (ship != nullptr)
                carrierOk = ((uint8_t (CC_THISCALL *)(void *, int32_t))0x00468670)(ship, value) != 0;
        } else if (flag288 != 0) {
            game::simulation::ObjectBase *donkey = TradingObjectAt(static_cast<uint32_t>(field284));
            if (donkey != nullptr && TradingKindOf(donkey) == 1) {
                void *const task = TradingFieldAt<void *>(donkey, 0x64);
                /* 0x448C10 (thiscall, one argument: the index; ret 4; not rebuilt) */
                carrierOk = ((uint8_t (CC_THISCALL *)(void *, int32_t))0x00448C10)(task, value) != 0;
            }
        } else if (flag294 != 0) {
            carrierOk = reinterpret_cast<game::simulation::CCart *>(cart)->CanAcceptGoods(value);
        }
        if (!carrierOk)
            continue;

        /* 0x43E710 (thiscall, two arguments: the word, the index; ret 8; ecx is not used; not rebuilt): the role's KindShortfall of the target */
        if (((int32_t (CC_THISCALL *)(void *, uint32_t, int32_t))0x0043E710)(this, word, value) == 0)
            continue;

        const uint32_t slot10 = reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(pile, 10))(pile);
        sum += slot10 + pile->byte47;
        if (tradeRole->Counter() == 0)
            continue;

        /* the sector of the pile's cell: the cell word, the high word of the record's first dword (20 bytes each) and the sector object */
        const uint32_t cell = static_cast<uint32_t>(pile->CellIndex());
        const uint16_t cellWord = GAME_VAR(uint16_t *, 0x00681DFC)[cell];
        const uint32_t sectorIndex = reinterpret_cast<const uint32_t *>(0x009040FCu)[5u * cellWord] >> 16;
        game::ecosector::CEcoSector *const sector = reinterpret_cast<game::ecosector::CEcoSector *const *>(0x007798A4u)[sectorIndex];
        const uint32_t slot15Again = reinterpret_cast<uint32_t (CC_THISCALL *)(void *)>(VFUNC(pile, 15))(pile);
        const uint32_t link = S4R_AINode_KindLink(sector, slot15Again);
        if (static_cast<int32_t>(link) < static_cast<int32_t>(tradeRole->Counter()))
            continue;
        sum += tradeRole->Counter();
    }
    return sum == 0;
}

/* 0x441430 (thiscall, one argument: the flag, its low byte; ret 4; not virtual). See the header. The target is the object of word17C when it
   is of kind 8 (else null). The amount of an index is the table1AB value (flag 0) or 0x43DF80 (raw, flag nonzero); an amount that is not
   positive is skipped. Without a target the amount is added. With one, the target role's KindShortfall must be nonzero and TestTable1D6
   (mask 2 for flag 0, else 8) must hold; then the table1AB value of the index is added (not the amount). */
int32_t CTradingBuildingRole::SumTradeAmounts(uint8_t flag)
{
    game::simulation::ObjectBase *target = nullptr;
    if (word17C != 0) {
        target = TradingObjectAt(word17C);
        if (target == nullptr || TradingKindOf(target) != 8)
            target = nullptr;
    }

    int32_t sum = 0;
    for (int32_t index = 0; index < 0x2B; ++index) {
        /* 0x43DF80 (thiscall, one argument: the index; ret 4; not rebuilt) */
        const int32_t amount = (flag == 0) ? static_cast<int8_t>(table1AB[index])
                                           : ((int32_t (CC_THISCALL *)(void *, int32_t))0x0043DF80)(this, index);
        if (amount <= 0)
            continue;
        if (target == nullptr) {
            sum += amount;
            continue;
        }
        game::roles::buildings::CTradingBuildingRole *const targetRole =
            reinterpret_cast<game::roles::buildings::CTradingBuildingRole *>(static_cast<game::simulation::CBuilding *>(target)->role);
        if (targetRole->KindShortfall(index) == 0)
            continue;
        if (TestTable1D6(index, (flag == 0) ? 2 : 8) == 0)
            continue;
        sum += static_cast<int8_t>(table1AB[index]);
    }
    return sum;
}

/* 0x441690 (thiscall, no arguments; ret 0; not virtual). See the header. The owner's type is read at +0x0C (the word, as the original does);
   the rebuilt CellObjectIdOf (0x4401A0) and PendingOrCellIdFour (0x440B30) take this as ecx and the owner as their argument. */
uint32_t CTradingBuildingRole::ChooseOwnerAction()
{
    if (word17C == 0 && word17E == 0)
        return 0;
    game::simulation::ObjectBase *const owner = TradingObjectAt(ownerId);
    if (owner == nullptr || TradingKindOf(owner) != 8)
        return 0;
    if (S4R_ObjectTaskArm_PendingOrCellIdFour(this, owner) != 0)
        return 3;
    if (S4R_ObjectTaskArm_CellObjectIdOf(this, owner) != 0)
        return 2;
    if (TradingFieldAt<uint16_t>(owner, 0x0C) != 0x20)
        return 0;
    if (word17C != 0 && TradingFieldAt<uint16_t>(TradingObjectAt(word17C), 0x0C) == 0x20)
        return 1;
    if (word17E != 0 && TradingFieldAt<uint16_t>(TradingObjectAt(word17E), 0x0C) == 0x20)
        return 1;
    return 0;
}

/* 0x43ED70 (thiscall, one argument: the building; ret 4; not virtual). See the header. The eax at the ret is kept: the early exits leave
   the building's flags (+0x14) or its role (+0x58) in eax, and the last call (0x43E3D0) leaves its own result. */
uint32_t CTradingBuildingRole::SweepTargetsForBuilding(game::simulation::CBuilding *building)
{
    const uint32_t flags = static_cast<uint32_t>(building->flags);
    if ((flags & 0x1000u) == 0)
        return flags;

    const uint32_t roleValue = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(building->role));
    if (building->role->byte1D == 0 && building->type != 0x21)
        return roleValue;

    for (int32_t index = 0; index < 0x2B; ++index) {
        if (table1D6[index] == 0)
            continue;
        /* 0x43DA60 and 0x441F00 (thiscall, two arguments: the building, the index; ret 8; not rebuilt) */
        ((void (CC_THISCALL *)(void *, game::simulation::CBuilding *, int32_t))0x0043DA60)(this, building, index);
        ((void (CC_THISCALL *)(void *, game::simulation::CBuilding *, int32_t))0x00441F00)(this, building, index);
        if (word17C == 0)
            continue;
        /* 0x43DEE0 (thiscall, one argument: the index; ret 4; rebuilt in CInputProcessor_Slots.cpp) */
        const int32_t sum = static_cast<int32_t>(S4R_SumMatchedSlots43DEE0(this, index));
        /* 0x43E160 (the index, 0) */
        const int32_t second = CountPilesForIndex(index, 0);
        if (sum <= 0 && second <= 0)
            continue;
        game::simulation::ObjectBase *const target = TradingObjectAt(word17C);
        if ((static_cast<uint32_t>(target->flags) & 0x1000u) == 0)
            continue;
        /* 0x43E870 (the building, 0; answers al) and 0x43E750 (the same arguments) */
        if (HasTradeTarget(building, 0) == 0)
            TryTradeTarget(building, 0);
    }

    /* 0x43E9C0 (thiscall, no arguments; ret 0), then IsDispatchDue (0x43EA00, answers al), then 0x43ECF0 when it answered true */
    RunOwnerRoleAction();
    if (IsDispatchDue())
        RunDispatchAction();
    /* 0x43E370 and 0x43ED30 (thiscall, no arguments; ret 0) */
    RefreshIfUnmatched();
    RunFlagActions();
    /* 0x43E3D0 (thiscall, no arguments; ret 0): its eax is the result of this function */
    return UpdatePileStates();
}

/* 0x441960 (thiscall, no arguments; ret 0; not virtual). See the header. The eax at the ret is not reproduced (it is a leftover of the
   register); the only caller, slot 11, sets its own result after the call. */
void CTradingBuildingRole::ClearTargetLinks()
{
    if (word17E != 0) {
        game::simulation::ObjectBase *const target = TradingObjectAt(word17E);
        if (target != nullptr && TradingKindOf(target) == 8) {
            game::roles::buildings::CTradingBuildingRole *const targetRole =
                reinterpret_cast<game::roles::buildings::CTradingBuildingRole *>(static_cast<game::simulation::CBuilding *>(target)->role);
            game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
            if (owner == nullptr || TradingKindOf(owner) != 8)
                owner = nullptr;
            /* the owner's id word (+0x08); a null owner reads address 0x08, as the original does */
            const uint32_t ownerIdWord = TradingFieldAt<uint16_t>(owner, 0x08);
            /* 0x4419C0 on the target's role */
            targetRole->ClearWord17EIfEquals(ownerIdWord);
        }
    }
    word17C = 0;
}

/* 0x4419C0 (thiscall, one argument: the id; ret 4; not virtual). See the header. */
void CTradingBuildingRole::ClearWord17EIfEquals(uint32_t id)
{
    if (word17E == id)
        word17E = 0;
}

/* 0x43E9C0 (thiscall, no arguments; ret 0; not virtual). See the header. */
void CTradingBuildingRole::RunOwnerRoleAction()
{
    const uint32_t choice = ChooseOwnerAction();
    if (choice == 1)
        ((void (CC_THISCALL *)(void *))0x0043F860)(this);
    else if (choice == 2)
        ((void (CC_THISCALL *)(void *))0x00440280)(this);
    else if (choice == 3)
        ((void (CC_THISCALL *)(void *))0x00440C60)(this);
}

/* 0x43ECF0 (thiscall, no arguments; ret 0; not virtual). See the header. */
void CTradingBuildingRole::RunDispatchAction()
{
    const uint32_t choice = ChooseOwnerAction();
    if (choice == 1)
        ClearShipTarget();
    else if (choice == 2)
        ClearDonkeyTarget();
    else if (choice == 3)
        RouteCartGoods();
}

/* 0x43ED30 (thiscall, no arguments; ret 0; not virtual). See the header. */
void CTradingBuildingRole::RunFlagActions()
{
    if (flag27D != 0)
        ((void (CC_THISCALL *)(void *))0x0043FC80)(this);
    if (flag289 != 0)
        ((void (CC_THISCALL *)(void *))0x00440620)(this);
    if (flag295 != 0)
        ((void (CC_THISCALL *)(void *))0x00440F30)(this);
}

/* 0x43E370 (thiscall, no arguments; ret 0; not virtual). See the header. The stdcall 0x4B17F0 is the rebuilt compare; 0x4B0F70 is the
   original (it has an EH frame, not reproduced here: it is only called). */
void CTradingBuildingRole::RefreshIfUnmatched()
{
    if (word17E == 0)
        return;
    const uint32_t first = S4R_CompareObjectsGrid4B17F0(static_cast<uint32_t>(ownerId), word17E);
    const uint8_t firstByte = static_cast<uint8_t>(first);
    const uint8_t secondByte = static_cast<uint8_t>(
        ((uint32_t (CC_STDCALL *)(uint32_t, uint32_t))0x004B0F70)(static_cast<uint32_t>(ownerId), word17E));
    if (secondByte == 0 || firstByte == 0)
        RefreshTradePiles();
}

/* 0x43B3F0 (thiscall, no arguments; ret 0; not virtual). See the header. The EH frame of the original is not reproduced: it keeps no local
   object, and the callees (the vptr store, free) do not throw. */
void CTradingBuildingRole::ReleaseOwnedBlocks()
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(static_cast<uintptr_t>(0x005C639Cu));
    if (list2AC != nullptr) {
        /* 0x4B1180 (CInternationalTrader::SetVtableOnly, thiscall, no arguments; rebuilt) on the block, then the block is freed */
        reinterpret_cast<game::trade::CInternationalTrader *>(list2AC)->SetVtableOnly();
        ((void (CC_CDECL *)(void *))0x005AFEF6)(list2AC);
        list2AC = nullptr;
    }
    ((void (CC_CDECL *)(void *))0x005AFEF6)(entries2A0);
    entries2A0 = nullptr;
    entries2A4 = nullptr;
    *reinterpret_cast<uint32_t *>(pad2A8) = 0;
    ((void (CC_CDECL *)(void *))0x005AFEF6)(pileIds);
    pileIds = nullptr;
    pileEnd = nullptr;
    *reinterpret_cast<uint32_t *>(pad26C) = 0;
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(static_cast<uintptr_t>(0x005C4244u));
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

    ProbeTradeTargets();
    SweepEntriesA();
    SweepEntriesB();
    word17E = 0;
    DrawIconLinks();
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
            reinterpret_cast<game::roles::piles::CTradePileRole *>(role)->SetState(slot10 > 0 ? 1u : 0u);

            const uint32_t value = ((uint32_t (CC_THISCALL *)(void *))VFUNC(pile, 15))(pile);
            ClearTable1D6Bits(static_cast<int32_t>(value), 8);
            ClearTable1D6Bits(static_cast<int32_t>(value), 4);
            table201[value] = 0;
            table22C[value] = 0;
            field2B0 = 0;
        }
        ++i;
    } while (i < static_cast<int32_t>(static_cast<int8_t>(footprint->tradePileCount)));
}

/* 0x442190 (thiscall, two arguments: the index and the mask; ret 8; not virtual). table1D6[index] loses the bits of the mask (its low
   byte). The original loads the index into eax first and nothing changes eax after, so the index is returned (the callers of
   the original ignore it, as far as the listings show). */
int32_t game::roles::buildings::CTradingBuildingRole::ClearTable1D6Bits(int32_t index, int32_t mask)
{
    const uint8_t clearBits = static_cast<uint8_t>(~static_cast<uint8_t>(mask));
    table1D6[index] = static_cast<int8_t>(static_cast<uint8_t>(table1D6[index]) & clearBits);
    return index;
}

/* 0x43EE50 (thiscall, no arguments; ret 0; not virtual). The name is a guess. The entries are the 12-byte records from entries2A0 to
   entries2A4; begin and end are read again at every step, and the record is read by its index i (the original's ebx). A removal
   (KeyPairRemove, 0x43D230, with the id and the kind) steps i back by one before the step's increment, so the record that moved into
   the place is handled next; the second removal of the same step steps back once more. The eax left at the ret is not reproduced:
   none of the callers reads it.
   Kind 1: the object of the id must be of kind 2. Its GetDwordB8 (0x468BD0) equal to 2 runs ClearSecondaryIdAndDispatch and
   RunSecondaryDispatch (CTransportShip, 0x4688C0, 0x4687F0) and removes the record with kind 1. Then the byte +0xBD of the object, when
   set, removes it again with kind 1.
   Kind 2: the object of the id must be of kind 1; its dword +0x64 is the task owner. When GetDwordAt40 of the owner is 2, 0x448EC0 and
   0x448DE0 run and the record is removed with kind 2. Then when the owner's byte +0x68 is set, the record is removed with kind 2
   again, SetOwnerValue(1) runs and 0x449240.
   Kind 3: the object of the id must be of kind 2 or 4 and CCart::GetPending138 must be 2; then ReleaseObjectB and Notify run and the
   record is removed with kind 3.
   Bugs of the original kept: a null object or a kind-1 object with a null +0x64 reads address 0x64 (kind 2) or crashes on the kind
   byte (kind 1); GetDwordB8 of a null object reads address 0xB8. */
void game::roles::buildings::CTradingBuildingRole::SweepEntriesA()
{
    uint32_t i = 0;
    for (;;) {
        if (entries2A0 == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(entries2A4 - entries2A0);
        if (i >= static_cast<uint32_t>(count))
            break;

        const uint32_t id = static_cast<uint32_t>(entries2A0[i].dword0);
        const int32_t kind = entries2A0[i].dword4;
        if (kind == 1) {
            /* 0x43EF70 */
            game::simulation::ObjectBase *const obj = TradingObjectAt(id);
            if (TradingKindOf(obj) == 2 && obj != nullptr) {
                if (game::simulation::GetDwordB8(obj) == 2) {
                    /* 0x4688C0 (ClearSecondaryIdAndDispatch), then 0x4687F0 (RunSecondaryDispatch) on the ship */
                    game::simulation::CTransportShip *const ship = reinterpret_cast<game::simulation::CTransportShip *>(obj);
                    ship->ClearSecondaryIdAndDispatch();
                    ship->RunSecondaryDispatch();
                    game::tasks::KeyPairRemove(this, id, 1u);
                    --i;
                }
                if (TradingFieldAt<uint8_t>(obj, 0xBD) != 0) {
                    game::tasks::KeyPairRemove(this, id, 1u);
                    --i;
                }
            }
        } else if (kind == 2) {
            /* 0x43EF03 */
            game::simulation::ObjectBase *obj = TradingObjectAt(id);
            if (obj == nullptr || TradingKindOf(obj) != 1)
                obj = nullptr;
            void *const owner = TradingFieldAt<void *>(obj, 0x64);
            if (game::tasks::GetDwordAt40(owner) == 2) {
                static_cast<game::roles::settlers::CDonkeyRole *>(owner)->ReleaseTarget38();
                static_cast<game::roles::settlers::CDonkeyRole *>(owner)->ReleaseTarget34();
                game::tasks::KeyPairRemove(this, id, 2u);
                --i;
            }
            if (TradingFieldAt<uint8_t>(owner, 0x68) != 0) {
                game::tasks::KeyPairRemove(this, id, 2u);
                game::tasks::SetOwnerValue(owner, 1u);
                static_cast<game::roles::settlers::CDonkeyRole *>(owner)->SwapTargets();
                --i;
            }
        } else if (kind == 3) {
            /* 0x43EEB6 */
            game::simulation::ObjectBase *const obj = TradingObjectAt(id);
            if (obj != nullptr && (TradingKindOf(obj) == 4 || TradingKindOf(obj) == 2)) {
                game::simulation::CCart *const cart = reinterpret_cast<game::simulation::CCart *>(obj);
                if (cart->GetPending138() == 2) {
                    cart->ReleaseObjectB();
                    cart->Notify();
                    game::tasks::KeyPairRemove(this, id, 3u);
                    --i;
                }
            }
        }
        ++i;
    }
}

/* 0x43F000 (thiscall, no arguments; ret 0; not virtual). The name is a guess. The same record walk as SweepEntriesA (begin and end read
   at every step, the index i, a removal steps i back). The eax left at the ret is not reproduced.
   Kind 1: the object of the id is kept when its kind is 2 or 4 (else null, the original's select). GetDwordB8 of it (0x468BD0, a null
   object crashes there) equal to 1 runs RunSecondaryDispatch (0x4687F0) and removes the record with kind 1.
   Kind 2: the object of the id must be of kind 1; its dword +0x64 is the task owner. When GetDwordAt40 of the owner is 1, 0x448DE0
   runs and the record is removed with kind 2.
   Kind 3: the object of the id must be of kind 2 or 4 and CCart::GetPending138 must be 1; then Notify runs and the record is removed
   with kind 3. For a null object or another kind the record is removed with kind 3 and the index is NOT stepped back, so the next
   record is skipped (bug of the original kept). */
void game::roles::buildings::CTradingBuildingRole::SweepEntriesB()
{
    uint32_t i = 0;
    for (;;) {
        if (entries2A0 == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(entries2A4 - entries2A0);
        if (i >= static_cast<uint32_t>(count))
            break;

        const uint32_t id = static_cast<uint32_t>(entries2A0[i].dword0);
        const int32_t kind = entries2A0[i].dword4;
        if (kind == 1) {
            /* 0x43F117 */
            game::simulation::ObjectBase *obj = TradingObjectAt(id);
            if (obj != nullptr) {
                const uint8_t objKind = TradingKindOf(obj);
                if (objKind != 4 && objKind != 2)
                    obj = nullptr;
            }
            if (game::simulation::GetDwordB8(obj) == 1) {
                /* 0x4687F0 (RunSecondaryDispatch) on the ship */
                reinterpret_cast<game::simulation::CTransportShip *>(obj)->RunSecondaryDispatch();
                game::tasks::KeyPairRemove(this, id, 1u);
                --i;
            }
        } else if (kind == 2) {
            /* 0x43F0D6 */
            game::simulation::ObjectBase *obj = TradingObjectAt(id);
            if (obj == nullptr || TradingKindOf(obj) != 1)
                obj = nullptr;
            void *const owner = TradingFieldAt<void *>(obj, 0x64);
            if (game::tasks::GetDwordAt40(owner) == 1) {
                static_cast<game::roles::settlers::CDonkeyRole *>(owner)->ReleaseTarget34();
                game::tasks::KeyPairRemove(this, id, 2u);
                --i;
            }
        } else if (kind == 3) {
            /* 0x43F06E */
            game::simulation::ObjectBase *const obj = TradingObjectAt(id);
            if (obj != nullptr && (TradingKindOf(obj) == 4 || TradingKindOf(obj) == 2)) {
                game::simulation::CCart *const cart = reinterpret_cast<game::simulation::CCart *>(obj);
                if (cart->GetPending138() == 1) {
                    cart->Notify();
                    game::tasks::KeyPairRemove(this, id, 3u);
                    --i;
                }
            } else {
                /* the removal without the step back (0x43F092): the index moves on, so the next record is skipped */
                game::tasks::KeyPairRemove(this, id, 3u);
            }
        }
        ++i;
    }
}

/* 0x43F190 (thiscall, no arguments; ret 0; not virtual). The name is a guess. blocked is true when the object of word17C has the flags
   0x3000000 (read from the object, which is not checked for null, as in the original). Then, in this order, only the first one set acts:
   flag27C: blocked runs 0x43FBB0 on the role; else 0x468AC0 gets the object of field278 when it is of kind 2 or 4 (else null).
   flag294: blocked runs 0x440DF0 on the role; else CCart::RefreshSectorLink (0x460B60) gets the object of field290 when it is of kind 2
   or 4 (else null).
   flag288: blocked runs 0x4405A0 on the role; else CDonkeyRole::TaskEndCheck (0x449370) runs on the dword +0x64 of the object of
   field284 when that object is of kind 1 (else null: the read of address 0x64, a crash, as in the original). Its bool is not kept.
   The eax left at the ret is not reproduced: the callers (0x4415B8, 0x441D44) do not read it. */
void game::roles::buildings::CTradingBuildingRole::ProbeTradeTargets()
{
    bool blocked = false;
    if (word17C != 0) {
        const game::simulation::ObjectBase *const target = TradingObjectAt(word17C);
        if ((static_cast<uint32_t>(target->flags) & 0x3000000u) != 0)
            blocked = true;
    }

    if (flag27C != 0) {
        if (blocked) {
            ClearShipTarget();
            return;
        }
        game::simulation::ObjectBase *arg = TradingObjectAt(static_cast<uint32_t>(field278));
        if (arg != nullptr && TradingKindOf(arg) != 4 && TradingKindOf(arg) != 2)
            arg = nullptr;
        /* the ship's reset (0x468AC0, CTransportShip::ResetSecondaryDispatch); a null ship crashes on its +0xB0, as the original does */
        reinterpret_cast<game::simulation::CTransportShip *>(arg)->ResetSecondaryDispatch();
        return;
    }

    if (flag294 != 0) {
        if (blocked) {
            RouteCartGoods();
            return;
        }
        game::simulation::ObjectBase *arg = TradingObjectAt(static_cast<uint32_t>(field290));
        if (arg != nullptr && TradingKindOf(arg) != 4 && TradingKindOf(arg) != 2)
            arg = nullptr;
        /* 0x460B60 is CCart::RefreshSectorLink (rebuilt) */
        reinterpret_cast<game::simulation::CCart *>(arg)->RefreshSectorLink();
        return;
    }

    if (flag288 != 0) {
        if (blocked) {
            ClearDonkeyTarget();
            return;
        }
        game::simulation::ObjectBase *obj = TradingObjectAt(static_cast<uint32_t>(field284));
        if (obj == nullptr || TradingKindOf(obj) != 1)
            obj = nullptr;
        void *const role = TradingFieldAt<void *>(obj, 0x64);
        /* 0x449370 is CDonkeyRole::TaskEndCheck (rebuilt) */
        reinterpret_cast<game::roles::settlers::CDonkeyRole *>(role)->TaskEndCheck();
    }
}

/* 0x43CD30 (thiscall, no arguments; ret 0; not virtual). The name is a guess. DrawIconLinkTo runs for word17C when it is nonzero, then for
   word17E when it is nonzero. The eax left at the ret is not reproduced: the callers that return it (0x43CCCB, 0x441A17) are not
   part of this port, and the value depends on the last word read, so it is not defined by the listing. */
void game::roles::buildings::CTradingBuildingRole::DrawIconLinks()
{
    if (word17C != 0)
        DrawIconLinkTo(word17C);
    if (word17E != 0)
        DrawIconLinkTo(word17E);
}

/* one block of 0x43CD30 for the object id `word`. The owner is the object of ownerId and the object is the one of `word`. When both are
   buildings (type 0x20), their +0x50 points are used with the mode 0x100; else their +0x4C points with the mode 0. The owner's point
   is kept in the globals 0x72C3B0 (x) and 0x72C3B4 (y) and the link is drawn by 0x4029C0 with the owner's position (+0x18: x, y)
   after the point of the object 0x519F80 draws the path (the callback 0x43DA20); the globals are read again for the object's
   point after that call. Then the icon layer is switched on (IGfxEngine::EnableIconLayer, true). */
void game::roles::buildings::CTradingBuildingRole::DrawIconLinkTo(uint16_t word)
{
    game::simulation::ObjectBase *const target = TradingObjectAt(word);
    game::simulation::ObjectBase *const owner = TradingObjectAt(ownerId);
    const bool bothBuildings = owner->type == 0x20 && target->type == 0x20;
    const uintptr_t pointOffset = bothBuildings ? 0x50u : 0x4Cu;
    const int32_t ownerPoint = TradingFieldAt<int32_t>(owner, pointOffset);
    const int32_t targetPoint = TradingFieldAt<int32_t>(target, pointOffset);
    const uint32_t mode = bothBuildings ? 0x100u : 0u;

    GAME_VAR(uint32_t, 0x0072C3B0) = static_cast<uint32_t>(ownerPoint) & 0xFFFFu;
    GAME_VAR(int32_t, 0x0072C3B4) = ownerPoint >> 16;
    const int32_t ownerPos = static_cast<int>(owner->pos);
    /* 0x4029C0 (cdecl, four arguments: x, y, the low and the high word of the position; ret 0) */
    ((void (CC_CDECL *)(uint32_t, int32_t, uint32_t, int32_t))0x004029C0)(
        static_cast<uint32_t>(ownerPoint) & 0xFFFFu, ownerPoint >> 16,
        static_cast<uint32_t>(ownerPos) & 0xFFFFu, ownerPos >> 16);

    /* 0x519F80 is game::astar::EnumeratePath (rebuilt; cdecl, four arguments: start, goal, the callback 0x43DA20, the mode) */
    game::astar::EnumeratePath(game::map::MapPosition(ownerPoint), game::map::MapPosition(targetPoint),
                               reinterpret_cast<void *>(static_cast<uintptr_t>(0x0043DA20u)), mode);

    const int32_t targetPos = static_cast<int>(target->pos);
    ((void (CC_CDECL *)(uint32_t, int32_t, uint32_t, int32_t))0x004029C0)(
        GAME_VAR(uint32_t, 0x0072C3B0), GAME_VAR(int32_t, 0x0072C3B4),
        static_cast<uint32_t>(targetPos) & 0xFFFFu, targetPos >> 16);

    engine::IGfxEngine::Current()->EnableIconLayer(true);
}

/* 0x43FBB0 (thiscall, no arguments; ret 0; not virtual). The name is a guess. The ship of field278 is kept only when it is of kind 2 or
   4; its byte +0xBD (read before and after the 0x43CD10 call, as the original does) is the flag of 0x43CD10, which picks word17C or
   word17E. The object of that word must be of kind 8, else nothing runs. Then KeyPairAdd(building role, field278, 1, byte +0xBD),
   SetDwordB8(ship, 1), and the ship gets the owner's id (the owner is kept only when of kind 8, else null) through 0x468A90, then
   0x4689F0 runs on the ship. Field278 and flag27C are cleared. Bug of the original kept: a null ship reads address 0xBD.
   The eax left at the ret is not reproduced: it depends on 0x4689F0; the callers (ProbeTradeTargets and the dispatcher 0x43ECF0)
   do not read it. */
void game::roles::buildings::CTradingBuildingRole::ClearShipTarget()
{
    if (field278 == 0)
        return;

    game::simulation::ObjectBase *ship = TradingObjectAt(static_cast<uint32_t>(field278));
    if (ship == nullptr || (TradingKindOf(ship) != 2 && TradingKindOf(ship) != 4))
        ship = nullptr;

    const uint8_t flagBD = TradingFieldAt<uint8_t>(ship, 0xBD);
    const uint32_t word = PickTargetWord(flagBD);
    game::simulation::ObjectBase *building = TradingObjectAt(word);
    if (building == nullptr || TradingKindOf(building) != 8)
        return;

    game::tasks::KeyPairAdd(static_cast<game::simulation::CBuilding *>(building)->role, static_cast<uint32_t>(field278), 1u,
                            TradingFieldAt<uint8_t>(ship, 0xBD));
    game::simulation::SetDwordB8(ship, 1u);

    game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
    if (owner == nullptr || TradingKindOf(owner) != 8)
        owner = nullptr;
    const uint32_t ownerIdWord = TradingFieldAt<uint16_t>(owner, 0x08);

    static_cast<game::simulation::CTransportShip *>(ship)->SetPointB0FromObject(ownerIdWord);
    static_cast<game::simulation::CTransportShip *>(ship)->PostPositionOfIdA8();

    field278 = 0;
    flag27C = 0;
}

/* 0x440DF0 (thiscall, no arguments; ret 0; not virtual). The name is a guess. The cart of field290 is kept only when it is of kind 2 or 4
   (else null). The building is the object of word17C when it is of kind 8 (else null); its point (+0x4C) is read before the cart's
   position (+0x18), as the original does. FindPath (flags 2) writes into a 0x58-byte result: the original's frame ends there, so the
   result is that size. When a path is found: the cart's byte +0x13D is read, KeyPairAdd(building role, field290, 3, byte), then
   SetPending138(1), ApplyObjectA and RegisterForLogicUpdate(1) run on the cart. Otherwise, for each kind 0 to 0x2A: the count of the
   kind (CountGoods); when it is not zero and KindShortfall (0x43C510) answers 0, the count goes in
   chunks of up to eight (a signed compare: the chunk is the count when it is at most eight) to the pile manager at the building's
   point (the point is read again for each chunk; x is the low word, y the high word, signed), and each chunk is removed from the cart
   (RemoveGoods); then the cart's RefreshSectorLink runs. Both paths end with field290 and flag294 cleared.
   The eax left at the ret is not reproduced: it depends on the last callee of each path; the callers (the dispatcher 0x43ECF0 and
   ProbeTradeTargets) do not read it. */
void game::roles::buildings::CTradingBuildingRole::RouteCartGoods()
{
    if (field290 == 0)
        return;

    game::simulation::ObjectBase *carrier = TradingObjectAt(static_cast<uint32_t>(field290));
    if (carrier == nullptr || (TradingKindOf(carrier) != 2 && TradingKindOf(carrier) != 4))
        carrier = nullptr;

    game::simulation::ObjectBase *building = TradingObjectAt(static_cast<uint32_t>(word17C));
    if (building == nullptr || TradingKindOf(building) != 8)
        building = nullptr;

    const int32_t goal = TradingFieldAt<int32_t>(building, 0x4C);
    const game::map::MapPosition start = carrier->pos;
    uint8_t result[0x58];
    if (game::astar::AStarTiling::FindPath(start, game::map::MapPosition(goal), result, 2u) != 0) {
        game::simulation::CCart *const cart = reinterpret_cast<game::simulation::CCart *>(carrier);
        game::tasks::KeyPairAdd(static_cast<game::simulation::CBuilding *>(building)->role, static_cast<uint32_t>(field290), 3u,
                                cart->flag13D);
        cart->SetPending138(1);
        cart->ApplyObjectA();
        carrier->RegisterForLogicUpdate(1);
    } else {
        game::simulation::CCart *const cart = reinterpret_cast<game::simulation::CCart *>(carrier);
        for (int32_t kind = 0; kind < 0x2B; ++kind) {
            int32_t goods = cart->CountGoods(kind);
            if (goods == 0)
                continue;
            if (KindShortfall(kind) != 0)
                continue;
            do {
                const int32_t chunk = goods <= 8 ? goods : 8;
                const uint32_t point = TradingFieldAt<uint32_t>(building, 0x4C);
                game::simulation::CPileManager::Instance()->DepositNear(static_cast<int32_t>(point & 0xFFFFu),
                                                                        static_cast<int32_t>(point) >> 16, kind, chunk);
                cart->RemoveGoods(kind, chunk);
                goods -= chunk;
            } while (goods != 0);
        }
        cart->RefreshSectorLink();
    }

    field290 = 0;
    flag294 = 0;
}

/* 0x4405A0 (thiscall, no arguments; ret 0; not virtual). The name is a guess. The object of field284 is kept only when of kind 1 (else
   null); its task (+0x64) is the receiver of the calls. The task's byte +0x68 is read once and picks the word of 0x43CD10; SetPtrAt34
   gets that word, the task's +0x38 gets the owner's id (0x448EA0, not rebuilt), SetOwnerValue(task, 1) runs, then 0x448640 (not
   rebuilt) runs on the task. Field284 and flag288 are cleared. The eax left at the ret is not reproduced: it is the value of 0x448640;
   the callers (the dispatcher 0x43ECF0 and ProbeTradeTargets) do not read it. */
void game::roles::buildings::CTradingBuildingRole::ClearDonkeyTarget()
{
    if (field284 == 0)
        return;

    game::simulation::ObjectBase *obj = TradingObjectAt(static_cast<uint32_t>(field284));
    if (obj == nullptr || TradingKindOf(obj) != 1)
        obj = nullptr;
    void *const task = TradingFieldAt<void *>(obj, 0x64);

    const uint8_t flag68 = TradingFieldAt<uint8_t>(task, 0x68);
    const uint32_t word = PickTargetWord(flag68);
    game::tasks::SetPtrAt34(task, word);

    /* 0x448EA0 (thiscall, one argument: the owner's id; ret 4; not rebuilt): the task's +0x38 */
    ((void (CC_THISCALL *)(void *, uint32_t))0x00448EA0)(task, ownerId);
    game::tasks::SetOwnerValue(task, 1u);
    /* 0x448640 (thiscall, no arguments; ret 0; not rebuilt) */
    ((void (CC_THISCALL *)(void *))0x00448640)(task);

    field284 = 0;
    flag288 = 0;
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

/* 0x442190 (thiscall, two arguments; ret 8): the thunk of CTradingBuildingRole::ClearTable1D6Bits; eax is the index */
CC_THISCALL int32_t S4R_CTradingBuildingRole_ClearTable1D6Bits(game::roles::buildings::CTradingBuildingRole *self, int32_t index, int32_t mask)
{
    const int32_t r = self->ClearTable1D6Bits(index, mask);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x43EE50 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_SweepEntriesA(game::roles::buildings::CTradingBuildingRole *self)
{
    self->SweepEntriesA();
    S4R_NO_TAIL_JUMP();
}

/* 0x43F000 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_SweepEntriesB(game::roles::buildings::CTradingBuildingRole *self)
{
    self->SweepEntriesB();
    S4R_NO_TAIL_JUMP();
}

/* 0x43F190 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_ProbeTradeTargets(game::roles::buildings::CTradingBuildingRole *self)
{
    self->ProbeTradeTargets();
    S4R_NO_TAIL_JUMP();
}

/* 0x43CD30 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_DrawIconLinks(game::roles::buildings::CTradingBuildingRole *self)
{
    self->DrawIconLinks();
    S4R_NO_TAIL_JUMP();
}

/* 0x43FBB0 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_ClearShipTarget(game::roles::buildings::CTradingBuildingRole *self)
{
    self->ClearShipTarget();
    S4R_NO_TAIL_JUMP();
}

/* 0x440DF0 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_RouteCartGoods(game::roles::buildings::CTradingBuildingRole *self)
{
    self->RouteCartGoods();
    S4R_NO_TAIL_JUMP();
}

/* 0x4405A0 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_ClearDonkeyTarget(game::roles::buildings::CTradingBuildingRole *self)
{
    self->ClearDonkeyTarget();
    S4R_NO_TAIL_JUMP();
}

/* 0x43CD10 (thiscall, one argument: the flag; ret 4) */
CC_THISCALL uint32_t S4R_CTradingBuildingRole_PickTargetWord(game::roles::buildings::CTradingBuildingRole *self, uint32_t flag)
{
    const uint32_t r = self->PickTargetWord(static_cast<uint8_t>(flag));
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x43C510 (thiscall, one argument: the kind; ret 4) */
CC_THISCALL int32_t S4R_CTradingBuildingRole_KindShortfall(game::roles::buildings::CTradingBuildingRole *self, int32_t kind)
{
    const int32_t r = self->KindShortfall(kind);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x43ED70 (thiscall, one argument: the building; ret 4) */
CC_THISCALL uint32_t S4R_CTradingBuildingRole_SweepTargetsForBuilding(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building)
{
    const uint32_t r = self->SweepTargetsForBuilding(building);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x441960 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_ClearTargetLinks(game::roles::buildings::CTradingBuildingRole *self)
{
    self->ClearTargetLinks();
    S4R_NO_TAIL_JUMP();
}

/* 0x43B3F0 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_ReleaseOwnedBlocks(game::roles::buildings::CTradingBuildingRole *self)
{
    self->ReleaseOwnedBlocks();
    S4R_NO_TAIL_JUMP();
}

/* 0x4419C0 (thiscall, one argument: the id; ret 4) */
CC_THISCALL void S4R_CTradingBuildingRole_ClearWord17EIfEquals(game::roles::buildings::CTradingBuildingRole *self, uint32_t id)
{
    self->ClearWord17EIfEquals(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x43E9C0 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_RunOwnerRoleAction(game::roles::buildings::CTradingBuildingRole *self)
{
    self->RunOwnerRoleAction();
    S4R_NO_TAIL_JUMP();
}

/* 0x43ECF0 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_RunDispatchAction(game::roles::buildings::CTradingBuildingRole *self)
{
    self->RunDispatchAction();
    S4R_NO_TAIL_JUMP();
}

/* 0x43ED30 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_RunFlagActions(game::roles::buildings::CTradingBuildingRole *self)
{
    self->RunFlagActions();
    S4R_NO_TAIL_JUMP();
}

/* 0x43E370 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_RefreshIfUnmatched(game::roles::buildings::CTradingBuildingRole *self)
{
    self->RefreshIfUnmatched();
    S4R_NO_TAIL_JUMP();
}

/* 0x43E160 (thiscall, two arguments: the index, the flag; ret 8) */
CC_THISCALL int32_t S4R_CTradingBuildingRole_CountPilesForIndex(game::roles::buildings::CTradingBuildingRole *self, int32_t index, uint32_t flag)
{
    const int32_t r = self->CountPilesForIndex(index, static_cast<uint8_t>(flag));
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x43E3D0 (thiscall, no arguments; ret 0) */
CC_THISCALL uint32_t S4R_CTradingBuildingRole_UpdatePileStates(game::roles::buildings::CTradingBuildingRole *self)
{
    const uint32_t r = self->UpdatePileStates();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x43E870 (thiscall, two arguments: the building, the flag; ret 8; answers al) */
CC_THISCALL uint8_t S4R_CTradingBuildingRole_HasTradeTarget(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, uint32_t flag)
{
    const uint8_t r = self->HasTradeTarget(building, flag);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x43E750 (thiscall, two arguments: the building, the flag; ret 8) */
CC_THISCALL void S4R_CTradingBuildingRole_TryTradeTarget(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, uint32_t flag)
{
    self->TryTradeTarget(building, flag);
    S4R_NO_TAIL_JUMP();
}

/* 0x43EA00 (thiscall, no arguments; ret 0; answers al) */
CC_THISCALL uint8_t S4R_CTradingBuildingRole_IsDispatchDue(game::roles::buildings::CTradingBuildingRole *self)
{
    bool r = self->IsDispatchDue();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

/* 0x43E230 (thiscall, two arguments: the index, the flag (a byte); ret 8) */
CC_THISCALL int32_t S4R_CTradingBuildingRole_SumCountersForIndex(game::roles::buildings::CTradingBuildingRole *self, int32_t index, uint32_t flag)
{
    int32_t r = self->SumCountersForIndex(index, static_cast<uint8_t>(flag));
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x441690 (thiscall, no arguments; ret 0; returns eax) */
CC_THISCALL uint32_t S4R_CTradingBuildingRole_ChooseOwnerAction(game::roles::buildings::CTradingBuildingRole *self)
{
    uint32_t r = self->ChooseOwnerAction();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x441430 (thiscall, one argument: the flag, its low byte; ret 4; returns eax) */
CC_THISCALL int32_t S4R_CTradingBuildingRole_SumTradeAmounts(game::roles::buildings::CTradingBuildingRole *self, uint32_t flag)
{
    int32_t r = self->SumTradeAmounts(static_cast<uint8_t>(flag));
    S4R_NO_TAIL_JUMP();
    return r;
}

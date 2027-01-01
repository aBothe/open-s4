/* CTradingBuildingRole.cpp - CTradingBuildingRole (CTradingBuildingRole.hpp): 0x43B3D0 (slot 2), 0x43B3B0 (slot 0), 0x43CA70 (slot 5),
   0x43C0B0 (slot 7), 0x43C100 (slot 8), 0x4415A0 (slot 11), 0x43C2B0 (slot 14), 0x43C440 (slot 17), 0x43C610 (slot 19),
   0x43B3C0 (slot 10), 0x43B390 (slot 13), 0x441640 (slot 23), 0x43B3A0 (slot 28), 0x43C180 (slot 12), 0x43C6F0 (slot 6),
   0x43C8C0 (slot 3), 0x43D500 (NotifyOwnerList), 0x441750 (NotifyOwnerListPair), 0x43FBB0 (ClearShipTarget), 0x440DF0
   (RouteCartGoods), 0x4405A0 (ClearDonkeyTarget), 0x43EA00 (IsDispatchDue), 0x43E230 (SumCountersForIndex), 0x441690
   (ChooseOwnerAction), 0x441430 (SumTradeAmounts). Not rebuilt: see the header. */
#include "game/movement/TradingBlockRecord.hpp"
#include "game/CPlayerManager.hpp"
#include "msvc6_vector.h"
#include "game/map/TileRecord.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/trade/CInternationalTrader.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "util/SUShortVector.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "UnwindGuard.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "game/CGameSettings.hpp"
#include "game/info/CPortInfo.hpp"
#include "msvc6.h"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "CInputProcessor.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/piles/CTradePileRole.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/ObjectFlag13D.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "engine/IGfxEngine.hpp"
#include "util/BlockPool.hpp"
#include "util/TSparseMapU8.hpp"
#include "game/map/CellRecordMap.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/EntityConstants.hpp"
#include "engine/IEventEngine.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/objects/CCart.hpp"
#include "game/objects/CTransportShip.hpp"
#include "game/objects/CSettler.hpp"
#include "game/info/CInfoExchange.hpp"
#include "game/simulation/NearestObject.hpp"
#include "game/tasks/TaskEntryList.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/simulation/ObjectByteFields.hpp"
#include "game/tasks/KeyPairCount.hpp"
#include "game/tasks/KeyPairList.hpp"
#include "game/tasks/ObjectTaskArm.hpp"
#include "game/tasks/TaskOwnerFields.hpp"
#include "game/map/Landscape.hpp"

/* game globals and constants */
#define TRADING_KIND           0xD                                      /* the kind number of the trading building (slot 28) */

/* the rebuilt table forwarder 0x4B16D0 (CInputProcessor_Slots.cpp; stdcall, one argument: the player; ret 4) */
uint32_t CC_STDCALL S4R_TableFlagOr1C24(uint32_t index);
/* the rebuilt compare 0x4B17F0 (CInputProcessor_Slots.cpp; stdcall, two arguments: the owner id, the word; ret 8) */
uint32_t CC_STDCALL S4R_CompareObjectsGrid4B17F0(uint32_t id1, uint32_t id2);
/* the rebuilt table clear 0x4B1720 (CInputProcessor.hpp; stdcall, one argument: the object; ret 4) */
void CC_STDCALL S4R_RemoveFromTable4B1720(uint8_t *obj);
/* the rebuilt sum of the matched slots 0x43DEE0 (CInputProcessor_Slots.cpp; thiscall, one argument: the index; ret 4) */
uint32_t CC_THISCALL S4R_SumMatchedSlots43DEE0(void *self, int32_t index);
/* the rebuilt ArmTask 0x440920 (game/tasks/ArmTask.hpp; thiscall, three stack arguments; ret 0xC; bool) */
CC_THISCALL bool S4R_ArmTask(void *self, void *target, void *second, unsigned flag);
/* the rebuilt KeyPairCount 0x43D330 (game/tasks/KeyPairCount.hpp; thiscall, two stack arguments: the value, the flag; ret 8) */
CC_THISCALL int32_t S4R_KeyPairCount(void *self, unsigned value, unsigned flag);
/* the rebuilt AINode::KindLink 0x49A9A0 (CAIShaman.hpp; thiscall, one stack argument, the kind; ret 4; the word of the node's link table) */
uint32_t CC_THISCALL S4R_AINode_KindLink(void *node, uint32_t kind);
/* the rebuilt ObjectTaskArm helpers 0x4401A0 and 0x440B30 (game/tasks/ObjectTaskArm.hpp; thiscall, one object argument; ret 4) */
CC_THISCALL uint32_t S4R_ObjectTaskArm_CellObjectIdOf(void *unused, void *object);
CC_THISCALL uint32_t S4R_ObjectTaskArm_PendingOrCellIdFour(void *self, void *object);

/* the object of an id in the object table (0x738A4C: an array of object pointers indexed by the id) */
static game::simulation::ObjectBase *TradingObjectAt(uint32_t id)
{
    return game::simulation::CObjectList::Instance()[id];
}

/* the kind byte (+0x0A) of an object, read as the original reads it (a null object crashes here, as in the original) */
static uint8_t TradingKindOf(const game::simulation::ObjectBase *obj)
{
    return static_cast<uint8_t>(obj->kind);
}

/* the task (CDonkeyRole) of a donkey: the donkey's role at +0x64 (CSettler::role) */
static game::roles::settlers::CDonkeyRole *DonkeyTaskOf(game::simulation::ObjectBase *donkey)
{
    return static_cast<game::roles::settlers::CDonkeyRole *>(static_cast<game::simulation::CSettler *>(donkey)->role);
}

/* the 20-byte block record (at 0x9A4690) of a point: the row (the signed high word shifted by 4) times 64 plus the column (the low word
   shifted by 4). Word +4 is the head object id, signed word +6 the count. */
static game::movement::TradingBlockRecord *TradingBlockRecordOf(int32_t point)
{
    const int32_t row = (point >> 16) >> 4;
    const int32_t column = static_cast<int32_t>((static_cast<uint32_t>(point) & 0xFFFFu) >> 4);
    return reinterpret_cast<game::movement::TradingBlockRecord *>(&game::movement::WalkTables::CellLists()[(row * 64 + column) * 5]);
}

/* the ship of a block head: the object of the id when it is of kind 2 or 4, else null (a null head is read as null, as the original) */
static game::simulation::ObjectBase *TradingShipOfBlockHead(uint16_t headId)
{
    game::simulation::ObjectBase *obj = TradingObjectAt(headId);
    if (obj == nullptr)
        return nullptr;
    const uint8_t kind = TradingKindOf(obj);
    return (kind == 2 || kind == 4) ? obj : nullptr;
}

/* one node of the icon map for the line drawer 0x4029C0: a node of the pool at 0xA34540 (12 bytes). The pool guard is bit 0 of the byte at
   0xA34520 (not the guard of the other icon code), the pool init 0x4036E0 (perChunk 0x10, debug 0) and the atexit 0x4036C0 run once.
   The free head is at 0xA34550, the debug flag at 0xA34554 (the mark 0x5888E0 replaces the node). The size check of the wrapper
   0x402D10 (size 12 against the block size 12) cannot fail. Returns the node, or nullptr when the pool gives none. */
static uint8_t *AllocLineNode()
{
    util::BlockPool &pool = util::TSparseMapU8::Nodes();
    const uint8_t guard = util::TSparseMapU8::SparsePoolInitGuard();
    if ((guard & 1u) == 0) {
        util::TSparseMapU8::SparsePoolInitGuard() = static_cast<uint8_t>(guard | 1u);
        S4R_BlockPool_InitWrapper4036E0(&pool, 0x10, 0u);
        msvc6::AtExit(reinterpret_cast<void *>(&S4R_TSparseMapU8_ReleaseNodesAtExit)); /* 0x4036C0 */
    }
    void *slot = pool.freeHead;
    if (slot == nullptr) {
        /* 0x5888A0 (refill; thiscall-like on the pool, fastcall in the header) */
        pool.Refill();
        slot = pool.freeHead;
    }
    pool.freeHead = *reinterpret_cast<void *const *>(slot);
    void *node = slot;
    if (pool.debug != 0) {
        /* 0x5888E0 (the debug mark; its eax is the wrapper's result) */
        node = reinterpret_cast<void *>(static_cast<uintptr_t>(static_cast<uint32_t>(S4R_BlockPool_Mark(&pool, &slot))));
    }
    return node == nullptr ? nullptr : static_cast<uint8_t *>(node);
}

/* the plot of one cell of the line: the node with key x and value 0x11 is linked after the last node of the bucket row with a smaller
   key (the walk of 0x402A46..0x402A66, unsigned compares) and the count of the map (+0x20) grows by one. A null node from the pool
   skips the link and the count. */
static void PlotLineCell(int32_t x, int32_t row)
{
    util::TSparseMapU8 *const map = util::TSparseMapU8::IconLayer();
    util::TSparseMapU8::Node *prev = map->bucketsBegin[row];
    util::TSparseMapU8::Node *node = prev->next;
    while (node->key < static_cast<uint32_t>(x)) {
        prev = node;
        node = node->next;
    }
    util::TSparseMapU8::Node *const block = reinterpret_cast<util::TSparseMapU8::Node *>(AllocLineNode());
    if (block == nullptr) {
        return;
    }
    block->value = 0x11;
    block->key = static_cast<uint32_t>(x);
    block->next = prev->next;
    prev->next = block;
    map->nodeCount += 1;
}

/* 0x4029C0 (cdecl, four arguments: x0, y0, x1, y1; ret 0): the Bresenham line of the icon map. The end with the smaller x is the start
   (xa, ya); the other is (xb, yb). With |yb - ya| < dx (a shallow line) the x runs from xa to xb and the row (the bucket) moves by the
   sign of yb - ya when the error (starting at -(dx >> 1)) reaches zero; otherwise (a steep line) the row runs from the start to the end
   and the x moves when the error (starting at -(|dy| >> 1)) reaches zero: the x goes up from xa for yb >= ya and down from xb for
   yb < ya. The error steps are +|dy| / -dx (shallow) and +dx / -|dy| (steep). Each step plots (x, row) before the step. Written with
   signed compares, as the listing has jl / jge / jg. The EH frame: none. */
static void DrawIconLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    int32_t xa = x0;
    int32_t ya = y0;
    int32_t xb = x1;
    int32_t yb = y1;
    if (x1 < x0) {
        xa = x1;
        ya = y1;
        xb = x0;
        yb = y0;
    }
    const int32_t dx = xb - xa;
    int32_t absDy = yb - ya;
    if (absDy < 0) {
        absDy = -absDy;
    }

    if (absDy < dx) {
        /* shallow: x steps by one, the row by the sign of yb - ya */
        int32_t err = -(dx >> 1);
        if (yb >= ya) {
            int32_t row = ya;
            for (int32_t x = xa; x <= xb; ++x) {
                PlotLineCell(x, row);
                err += absDy;
                if (err >= 0) {
                    row += 1;
                    err -= dx;
                }
            }
        } else {
            int32_t row = ya;
            for (int32_t x = xa; x <= xb; ++x) {
                PlotLineCell(x, row);
                err += absDy;
                if (err >= 0) {
                    row -= 1;
                    err -= dx;
                }
            }
        }
        return;
    }

    /* steep: the row steps by one, the x by the sign of xb - xa (from xa up for yb >= ya, from xb down for yb < ya) */
    int32_t err = -(absDy >> 1);
    if (yb >= ya) {
        int32_t x = xa;
        for (int32_t row = ya; row <= yb; ++row) {
            PlotLineCell(x, row);
            err += dx;
            if (err >= 0) {
                ++x;
                err -= absDy;
            }
        }
    } else {
        int32_t x = xb;
        for (int32_t row = yb; row <= ya; ++row) {
            PlotLineCell(x, row);
            err += dx;
            if (err >= 0) {
                --x;
                err -= absDy;
            }
        }
    }
}

/* the hook of 0x4029C0 (cdecl, four arguments, ret 0). See DrawIconLine. */
void CC_CDECL S4R_DrawIconLine_4029C0(int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    DrawIconLine(x0, y0, x1, y1);
    S4R_NO_TAIL_JUMP();
}

/* 0x43DA20 (stdcall, two arguments: the x and the y of a path cell; ret 8; the callback of EnumeratePath): the icon line
   from the previous cell (the globals IconLinkX and IconLinkY, read before the line) to this cell, then this cell is kept as the
   previous one. */
void CC_STDCALL S4R_DrawPathCellLine_43DA20(int32_t x, int32_t y)
{
    DrawIconLine(static_cast<int32_t>(game::roles::buildings::CTradingBuildingRole::IconLinkX()),
                 game::roles::buildings::CTradingBuildingRole::IconLinkY(), x, y);
    game::roles::buildings::CTradingBuildingRole::IconLinkX() = static_cast<uint32_t>(x);
    game::roles::buildings::CTradingBuildingRole::IconLinkY() = y;
    S4R_NO_TAIL_JUMP();
}

namespace game {
namespace roles {
namespace buildings {

/* 0x43B3D0 (thiscall, one argument: the flags; ret 4): virtual slot 2 */
IBuildingRole *CTradingBuildingRole::ScalarDeleting(unsigned flags)
{
    this->CTradingBuildingRole::~CTradingBuildingRole();
    if ((flags & 1u) != 0)
        msvc6::OperatorDelete(this);
    return this;
}

/* 0x43B3B0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CTradingBuildingRole::TypeId()
{
    return CTradingBuildingRole::GlobalTypeId();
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
    footprint = &game::buildings::BuildingFootprint::At(index);
    if (list2AC != nullptr)
        S4R_TradeListSetOwner4B16F0(reinterpret_cast<uint8_t *>(list2AC), reinterpret_cast<uint8_t *>(building));
}

/* the tail of slots 8 and 11: the owner's cell, the word for the cell, and the cleanup in the sector of the record */
void CTradingBuildingRole::CleanUpOwnerNeed()
{
    game::simulation::ObjectBase *cellOwner = game::simulation::CObjectList::Instance()[ownerId];
    if (cellOwner == nullptr || static_cast<uint8_t>(cellOwner->kind) != static_cast<uint8_t>(game::simulation::ObjectKind::Building))
        cellOwner = nullptr;

    /* CBuilding::CellOfPoint4C: the owner may be null here, as in the original */
    const int cell = static_cast<game::simulation::CBuilding *>(cellOwner)->CellOfPoint4C();
    const uint16_t v = game::map::Landscape::Get().TileIds()[cell];

    /* the record of v: 20 bytes at 0x9040FC, the high word of its first dword is the sector index */
    const uint32_t sectorIndex = game::map::TileRecord::At(v).EcoSectorIndex();
    game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorIndex);
    sector->CleanUpBuildingNeed(ownerId);
}

/* 0x43C100 (thiscall, no arguments; ret 0): virtual slot 8 */
void CTradingBuildingRole::SwitchProduction()
{
    /* the base part of IBuildingRole (IBuildingRole::ToggleWorkingFlag, called directly, not virtually) */
    IBuildingRole::ToggleWorkingFlag();

    /* the owner's flags (0x1000 unset: 0x43EE50 and 0x43F000 run on the role) */
    game::simulation::ObjectBase *const owner = game::simulation::CObjectList::Instance()[ownerId];
    if (owner->HasNoFlag(game::simulation::ObjectFlags::Working)) {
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
        /* S4R_RemoveFromTable4B1720 (stdcall, one argument; ret 4) gets the owner, or null when it is not a building */
        game::simulation::ObjectBase *owner = game::simulation::CObjectList::Instance()[ownerId];
        if (owner == nullptr || static_cast<uint8_t>(owner->kind) != static_cast<uint8_t>(game::simulation::ObjectKind::Building))
            owner = nullptr;
        S4R_RemoveFromTable4B1720(reinterpret_cast<uint8_t *>(owner));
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
    game::simulation::ObjectBase *const owner = game::simulation::CObjectList::Instance()[ownerId];
    const uint32_t playerEntry = static_cast<uint32_t>(game::CPlayerManager::Info(static_cast<int>(owner->Player())).race);
    const uint32_t found = game::map::CellRecordMap::Find(static_cast<uint32_t>(key), playerEntry);

    for (int i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *pile = reinterpret_cast<game::simulation::CPile *>(game::simulation::CObjectList::Instance()[pileIds[i]]);
        if (pile == nullptr || static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        if (pile == nullptr)
            continue; /* bug of the original fixed: it read the missing pile */
        game::roles::IPileRole *const role = pile->role;
        const uint32_t value = pile->GetPileKind();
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
    hasTarget = 1;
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

/* 0x441E90 (thiscall, no arguments; ret 0): mov eax, 0x10 */
int32_t CTradingBuildingRole::ShortfallLimit()
{
    return 16;
}

/* 0x4421D0 (stdcall, one argument; ret 4): movsx eax, the byte; and al, 0xFC. The high bits stay the sign bits, so the result is the
   sign-extended byte with its low two bits cleared */
int32_t CTradingBuildingRole::ClearLowTwoBits(int8_t value)
{
    return static_cast<int32_t>(value) & ~3;
}

/* 0x441640 (thiscall, two arguments: the object, then the event; ret 8): virtual slot 23 */
void CTradingBuildingRole::Slot23(game::simulation::ObjectBase *obj, game::tasks::CEntityEvent *ev)
{
    if (ev->event == 9 && ev->data0 == static_cast<int>(primaryTargetId)) {
        primaryTargetId = 0;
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

/* the init guard byte of the icon node pool (bit 0 set once the pool is initialised) at 0xA340FD */
uint8_t s_iconNodePoolGuard;
inline uint8_t &IconNodePoolGuardByte() { return s_iconNodePoolGuard; }
/* the pair table of the trade piles (the ids and values of slot 10 and 15) at 0x794674 */
inline ::game::info::SlotValuePair *TradePairTable() { return ::game::info::CPortInfo::Instance().pairs; }

/* the pool of the icon nodes (0xA34540) for slot 12 and slot 3: the guard is bit 0 of the byte at 0xA340FD (the walk of
 * TSparseMapU8 uses 0xA340FC, so the two pools are not initialised by each other). The first free runs the pool init 0x4036E0
 * (perChunk 0x10, debug 0) and the atexit 0x4036C0. */
void FreeIconNodeTrading(util::TSparseMapU8::Node *node)
{
    uint8_t guard = IconNodePoolGuardByte();
    if ((guard & 1) == 0) {
        IconNodePoolGuardByte() = static_cast<uint8_t>(guard | 1);
        /* BlockPool::Init with the block size 12, perChunk 0x10, debug 0 */
        util::TSparseMapU8::Nodes().Init(12u, 0x10, 0);
        /* 0x5B0204 (cdecl atexit) with the pool's dtor 0x4036C0 */
        msvc6::AtExit(reinterpret_cast<void *>(&S4R_TSparseMapU8_ReleaseNodesAtExit)); /* 0x4036C0 */
    }
    util::TSparseMapU8::Nodes().FreeBlock(node);
}

/* the clear of the icon map (0x43C180): the walk over the buckets as in TSparseMapU8 (a node is freed only when another node
 * follows it), then the two counters of the map are cleared */
void ClearIconMapTrading()
{
    util::TSparseMapU8 *map = util::TSparseMapU8::IconLayer();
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
    map->nodeCount = 0;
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

    primaryTargetId = 0;
    secondaryTargetId = 0;

    const game::buildings::BuildingFootprint *const fp = footprint;
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t cell = static_cast<int32_t>(building->CellIndex());
    for (int j = 0; j < fp->tradePileCount; ++j) {
        /* the record j: the offsets of the cell (+0x3C, +0x3D) and its fields at +0x3F, +0x40, +0x41, +0x44 and +0x48 */
        const ::game::buildings::BuildingPileRecord &rec = fp->Pile(j);
        const int32_t x = cell % width + rec.xOffset;
        const int32_t y = cell / width + rec.yOffset;

        /* 0x41B1D0 (the pile manager; thiscall, nine stack arguments): the pile kind 0 and the amount 0 */
        const int pileIndex = game::simulation::CPileManager::Instance()->Create(x, y, 0, 0, static_cast<unsigned>(static_cast<int8_t>(rec.type)), rec.appearance, rec.patch, static_cast<uint16_t>(static_cast<uint32_t>(rec.xPixelOffset)), static_cast<uint16_t>(static_cast<uint32_t>(rec.yPixelOffset)));
        game::simulation::ObjectBase *const pile = game::simulation::CObjectList::Instance()[pileIndex];
        GivePileToOwner(pile, building->id);
        if (rec.patch == 1) {
            pile->RemoveFlag(game::simulation::ObjectFlags::Visible);
        }
        InsertOneWord(&pileIdsAlloc, pileEnd, pileIndex);
    }

    /* the building's point: the test offsets of the footprint (+0x2A, +0x2B) from the cell */
    const int32_t testX = cell % width + static_cast<int8_t>(fp->testDx);
    const int32_t testY = cell / width + static_cast<int8_t>(fp->testDy);
    building->point50 = static_cast<int32_t>(static_cast<uint32_t>(testY) << 16) + testX;

    S4R_RoleClearFields429A30(building->role);
    active = 1;

    if (building->HasFlag(game::simulation::ObjectFlags::Selected)) {
        CallSlot22(building, 0);
    }

    building->RegisterForLogicUpdate(0x0E);

    if (list2AC != nullptr) {
        /* 0x4B16F0 (thiscall, one argument: the building; ret 4) */
        S4R_TradeListSetOwner4B16F0(reinterpret_cast<uint8_t *>(list2AC), reinterpret_cast<uint8_t *>(building));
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
        CallSlot22(building, 1);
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
        if (footprint->inhabitant == 0 ||
            AcquireTarget(building) != 0) {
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
    if (owner->HasFlag(game::simulation::ObjectFlags::Working)) {
        if (list2AC != nullptr) {
            game::simulation::ObjectBase *const arg = (static_cast<uint8_t>(owner->kind) == 8) ? owner : nullptr;
            static_cast<game::trade::CInternationalTrader *>(list2AC)->ReleaseObject(arg);
        }
        SweepTargetsForBuilding(building);
    }
}

/* 0x43FF90 (thiscall, three stack arguments: the building, the target, the flag; ret 0xC; answers al; not virtual). The donkey
 * counterpart of AssignShipToTrade. Listing: when S4R_KeyPairCount(this, 2, flag) is nonzero the answer is 1. Else the object is
 * found in one of two ways: when 0x440140 (this, building; not rebuilt: the building's cell holds a kind 1 object of type 0x3C)
 * answers true, the cell object id of the building (S4R_ObjectTaskArm_CellObjectIdOf, zero gives 0) is looked up in the object
 * list; otherwise the nearest object of kind 1 and type 0x3C to the building's cell (point4C: x in the low word, y in the high
 * word) is FindNearestObject(1, 0x3C, player, x, y). Without an object the answer is 0. The object's donkey role (its role at +0x64,
 * DonkeyTaskOf) must have a zero field40 (S4R_TaskOwnerFields_GetDwordAt40), else the answer is 1. Then the donkey gets the
 * building's id (S4R_CDonkeyRole_SetField38), the target's id (S4R_TaskOwnerFields_SetPtrAt34) and 2 (SetOwnerValue). Its prevPos
 * becomes the position (+0x18) of the object of its donkeyId when that object is kind 1; a null object reads address 0x18 here, as
 * the original does. Then S4R_KeyPairList_Add(this, the object's id, 2, flag); the event {vtable 0x5C2524, event 10, type 0,
 * data0 0, data1 0, data2 the building's id} goes to the object's virtual slot 20; the donkey gets S4R_CDonkeyRole_SetTaskFlag
 * (flag). The answer is 1. The original's last store (the object of word 17E into the flag argument) is dead and not reproduced.
 * The frame's SEH handler only restores the trylevel around the event; the event has no destructor call, so nothing is cleaned up
 * on the normal path and no catch exists. */
uint8_t CTradingBuildingRole::AssignDonkeyToTrade(game::simulation::CBuilding *building, game::simulation::ObjectBase *target, uint32_t flag)
{
    if (S4R_KeyPairCount(this, 2u, flag) != 0)
        return 1;

    game::simulation::ObjectBase *found = nullptr;
    if (CellHoldsDonkey(building)) {
        const uint32_t cellObjectId = S4R_ObjectTaskArm_CellObjectIdOf(this, building);
        if (cellObjectId == 0)
            return 0;
        found = game::simulation::CObjectList::Instance()[cellObjectId];
    } else {
        const int x = building->point4C & 0xFFFF;
        const int y = building->point4C >> 16;
        found = static_cast<game::simulation::ObjectBase *>(
            S4R_FindNearestObject(1, 0x3Cu, building->Player(), x, y));
    }
    if (found == nullptr)
        return 0;

    game::roles::settlers::CDonkeyRole *const donkey = DonkeyTaskOf(found);
    if (S4R_TaskOwnerFields_GetDwordAt40(donkey) != 0)
        return 1;

    S4R_CDonkeyRole_SetField38(donkey, static_cast<uint32_t>(building->id));
    S4R_TaskOwnerFields_SetPtrAt34(donkey, static_cast<uint32_t>(target->id));
    S4R_TaskOwnerFields_SetOwnerValue(donkey, 2u);

    game::simulation::ObjectBase *donkeyObject = game::simulation::CObjectList::Instance()[donkey->donkeyId];
    if (donkeyObject == nullptr || static_cast<uint8_t>(donkeyObject->kind) != 1)
        donkeyObject = nullptr;
    /* a null object reads its position (+0x18) here, as the original does */
    donkey->prevPos = donkeyObject->pos;

    S4R_KeyPairList_Add(this, static_cast<unsigned>(found->id), 2u, flag);

    game::tasks::CEntityEvent entityEvent;
    entityEvent.event = 0x0A;
    entityEvent.type = 0;
    entityEvent.data0 = 0;
    entityEvent.data1 = 0;
    entityEvent.data2 = static_cast<int>(building->id);
    found->CallPostEvent(&entityEvent);

    S4R_CDonkeyRole_SetTaskFlag(donkey, flag);
    return 1;
}

/* the object of the id when it is of kind 2 or 4 (a cart or a ship), else null (the masks of 0x43E4E0) */
static game::simulation::ObjectBase *ShipOrCartAt(uint32_t id)
{
    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
    if (obj == nullptr)
        return nullptr;
    const uint8_t kind = static_cast<uint8_t>(obj->kind);
    return (kind == 2 || kind == 4) ? obj : nullptr;
}

/* the object of the id when it is of kind 1 (a settler), else null (the kind 2 entries and the hasDonkeyTarget branch of 0x43E4E0) */
static game::simulation::ObjectBase *SettlerAt(uint32_t id)
{
    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[id];
    if (obj == nullptr || static_cast<uint8_t>(obj->kind) != 1)
        return nullptr;
    return obj;
}

/* 0x43E4E0 (thiscall, one stack argument: the target's id; ret 4; not virtual; no result). Listing:
 * - the 12-byte entries of +0x2A0 are walked by index (the begin and the count, (end - begin) / 12, are read at each step). An
 *   entry's id is its id and its kind its kind. Kind 1: the object of the id (ShipOrCartAt) is a ship; when its byte +0xBD is
 *   zero and S4R_ObjectByteFields_GetDwordB8 answers 2, S4R_CTransportShip_SetIdA8 gets the target. Kind 2: the settler's donkey
 *   role (DonkeyTaskOf, a null settler reads its role at address 0x64 as the original does) gets SetPtrAt34 when entries[1].byte08
 *   is zero and S4R_TaskOwnerFields_GetDwordAt40 answers 2. Kind 3: a cart (ShipOrCartAt) with S4R_CCart_GetPending138 == 2 gets
 *   S4R_CCart_SetObjectIdA; a non-cart is removed from the key-pair list (S4R_KeyPairList_Remove(this, id, 3)). Other kinds: nothing.
 * - hasShipTarget: the ship of shipTargetId (ShipOrCartAt) gets SetIdA8 with the target, a null object included (the original calls on it);
 *   then the function ends.
 * - else hasCartTarget: the cart of cartTargetId (ShipOrCartAt) gets SetObjectIdA when it is not null; then the function ends.
 * - else hasDonkeyTarget: the donkey role of the settler of donkeyTargetId gets SetPtrAt34.
 * The first byte at the entry's +0x08 is not read. */
void CTradingBuildingRole::NotifyCarriersOfTarget(uint32_t targetId)
{
    for (uint32_t index = 0;; ++index) {
        const Entry2A0 *const begin = entries2A0;
        if (begin == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(reinterpret_cast<uintptr_t>(entries2A4) - reinterpret_cast<uintptr_t>(begin)) / 12;
        if (index >= static_cast<uint32_t>(count))
            break;

        const Entry2A0 &entry = begin[index];
        const uint32_t entryId = static_cast<uint32_t>(entry.id);
        switch (entry.kind) {
        case 1: {
            game::simulation::CTransportShip *const ship = static_cast<game::simulation::CTransportShip *>(ShipOrCartAt(entryId));
            if (ship->signedCountMode == 0 && S4R_ObjectByteFields_GetDwordB8(ship) == 2)
                S4R_CTransportShip_SetIdA8(ship, targetId);
            break;
        }
        case 2: {
            game::roles::settlers::CDonkeyRole *const donkey = DonkeyTaskOf(SettlerAt(entryId));
            if (donkey->entries[1].byte08 == 0 && S4R_TaskOwnerFields_GetDwordAt40(donkey) == 2)
                S4R_TaskOwnerFields_SetPtrAt34(donkey, targetId);
            break;
        }
        case 3: {
            game::simulation::ObjectBase *const cart = ShipOrCartAt(entryId);
            if (cart == nullptr) {
                S4R_KeyPairList_Remove(this, entryId, static_cast<unsigned>(entry.kind));
            } else if (S4R_CCart_GetPending138(static_cast<game::simulation::CCart *>(cart)) == 2) {
                S4R_CCart_SetObjectIdA(static_cast<game::simulation::CCart *>(cart), static_cast<int32_t>(targetId));
            }
            break;
        }
        default:
            break;
        }
    }

    if (hasShipTarget != 0) {
        game::simulation::ObjectBase *const ship = ShipOrCartAt(static_cast<uint32_t>(shipTargetId));
        S4R_CTransportShip_SetIdA8(static_cast<game::simulation::CTransportShip *>(ship), targetId);
        return;
    }
    if (hasCartTarget != 0) {
        game::simulation::ObjectBase *const cart = ShipOrCartAt(static_cast<uint32_t>(cartTargetId));
        if (cart != nullptr)
            S4R_CCart_SetObjectIdA(static_cast<game::simulation::CCart *>(cart), static_cast<int32_t>(targetId));
        return;
    }
    if (hasDonkeyTarget != 0)
        S4R_TaskOwnerFields_SetPtrAt34(DonkeyTaskOf(SettlerAt(static_cast<uint32_t>(donkeyTargetId))), targetId);
}

/* 0x43CD10 (thiscall, one argument: the flag, its low byte; ret 4; not virtual): secondaryTargetId when the flag is nonzero, else primaryTargetId. */
uint16_t CTradingBuildingRole::PickTargetWord(uint8_t flag)
{
    return flag != 0 ? secondaryTargetId : primaryTargetId;
}

/* 0x43C510 (thiscall, one argument: the kind; ret 4; not virtual). See the header. The loop body runs once per pile id, and the
   count is read from the footprint again after each pile, as the original does. */
int32_t CTradingBuildingRole::KindShortfall(int32_t kind)
{
    if (kind < 0 || kind >= 0x2B)
        return 0;

    /* the owner player's dword of 0x7D19B4 (12 dwords per player), the value the piles are matched with */
    game::simulation::ObjectBase *const owner = TradingObjectAt(ownerId);
    const uint32_t playerEntry = static_cast<uint32_t>(game::CPlayerManager::Info(static_cast<int>(owner->Player())).race);
    const uint32_t found = game::map::CellRecordMap::Find(static_cast<uint32_t>(kind), playerEntry);

    if (static_cast<int8_t>(footprint->tradePileCount) <= 0)
        return 0;

    uint32_t sum = 0;
    int32_t i = 0;
    do {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        if (pile == nullptr) { /* bug of the original fixed: it read the missing pile */
            ++i;
            continue;
        }
        game::roles::IPileRole *const role = pile->role;
        const uint32_t value = pile->GetPileKind();
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(role);
        if (value == found) {
            sum += game::simulation::CPile::kCapacity - tradeRole->Counter();
            /* virtual slot 10 of the pile (its meaning is not named) */
            sum -= pile->GetAmountByte();
            sum -= pile->reservedRoomCount;
        }
        const uint32_t state = tradeRole->State();
        if (state == 0 || state == 5)
            sum += game::simulation::CPile::kCapacity;
        ++i;
    } while (i < static_cast<int8_t>(footprint->tradePileCount));

    return static_cast<int32_t>(sum);
}

/* 0x43E870 (thiscall, two arguments: the building, the flag; ret 8; answers al; not virtual). See the header. */
uint8_t CTradingBuildingRole::HasTradeTarget(game::simulation::CBuilding *building, uint32_t flag)
{
    if (building == nullptr)
        return 0;
    game::simulation::ObjectBase *target = TradingObjectAt((static_cast<uint8_t>(flag) == 0) ? primaryTargetId : secondaryTargetId);
    if (target == nullptr || TradingKindOf(target) != 8)
        return 0;
    const uint32_t targetType = target->type;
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

/* 0x43F450 (thiscall, three stack arguments: the building, the target, the flag; ret 0xC; answers al; not virtual). Called by TryTradeTarget
   (0x43E750) for a building of type 0x20. The result al is 1 when the building is not of type 0x20, when the flag is set and 0x43F440
   (ecx: the target's role) answers nonzero, or when the ship is assigned; 0 when KeyPairCount(this, 1, flag) is nonzero, when no ship is
   found, or when the ship's dword +0xB8 (GetDwordB8) is nonzero. The ship is the object of 0x43F5E0 (building) when 0x43F720 and 0x43F680
   both answer nonzero for the building; otherwise it is the nearest object of the building's point (0x4BB900 with mode 2, the building's
   player, the point's x and y). The ship gets SetIdAC (the building's id) and SetIdA8 (the target's id), its dword +0xB8 becomes 2, then
   KeyPairAdd (this, the ship's id, 1, flag) runs, its dword +0xB0 takes the dword at +0x18 (the position), its byte +0xB4 becomes 1 and +0xB5
   becomes 0. Then the ship's virtual slot 20 gets a CEntityEvent {vtable 0x5C2524, event 0x11, type 0xD, data0 0, data1 = the building's
   point, data2 0}, 0x468E50 runs with the flag, and the role's requestCount is incremented. The EH frame of the original is not reproduced: it
   covers only the event record, which has no destructor, and no catch block. The name is a guess. */
uint8_t CTradingBuildingRole::AssignShipToTrade(game::simulation::CBuilding *building, game::simulation::ObjectBase *target, uint32_t flag)
{
    if (building->type != 0x20)
        return 1;
    if (static_cast<uint8_t>(flag) != 0) {
        /* 0x43F440 (HasShipAssigned): the target's role (+0x58) is the object it reads */
        void *const targetRole = static_cast<game::simulation::CBuilding *>(target)->role;
        if (static_cast<CTradingBuildingRole *>(targetRole)->HasShipAssigned())
            return 1;
    }
    if (S4R_KeyPairCount(this, 1, flag) != 0)
        return 0;

    game::simulation::ObjectBase *ship = nullptr;
    /* 0x43F720 (building; ret 4; ecx unused) and 0x43F680 (building; ret 4; reads this in ecx): both must answer nonzero */
    if (BlockShipInState3(building) && BlockShipActive(building)) {
        /* the id of the block's ship (0x43F5E0) */
        const uint32_t id = BlockShipId(building);
        if (id == 0)
            return 0;
        ship = TradingObjectAt(id);
    } else {
        /* FindNearestObject (4BB900): mode 2, 3, the player, the point's x (low word), the point's y (high word) */
        const int32_t point = building->point50;
        ship = game::simulation::FindNearestObject(2, 3u, static_cast<uint32_t>(building->Player()),
                                                   static_cast<int>(static_cast<uint32_t>(point) & 0xFFFFu), point >> 16);
    }
    if (ship == nullptr)
        return 0;
    /* 0x468BD0 (thiscall, no arguments; ret 0): GetDwordB8 of the ship */
    if (game::simulation::GetDwordB8(ship) != 0)
        return 0;

    /* 0x4688A0 and 0x4687D0 (thiscall, one argument; ret 4): CTransportShip::SetIdAC with the building's id, SetIdA8 with the target's id */
    static_cast<game::simulation::CTransportShip *>(ship)->SetIdAC(building->id);
    static_cast<game::simulation::CTransportShip *>(ship)->SetIdA8(target->id);
    /* 0x468BC0 (thiscall, one argument; ret 4): SetDwordB8 (2) */
    game::simulation::SetDwordB8(ship, 2u);
    /* 0x43CFC0 (thiscall, three stack arguments; ret 0xC; KeyPairAdd): (this, the ship's id, 1, the flag) */
    game::tasks::KeyPairAdd(this, ship->id, 1u, flag);

    /* the ship's dword +0xB0 (targetPoint) takes its dword at +0x18 (the position); 0x468BE0 and 0x468BF0 (one byte argument; ret 4) set +0xB4 to 1 and +0xB5 to 0 */
    static_cast<game::simulation::CTransportShip *>(ship)->targetPoint =static_cast<uint32_t>(static_cast<int>(ship->pos));
    game::simulation::SetByteB4(ship, 1);
    game::simulation::SetByteB5(ship, 0);

    /* the event record of the original: CEntityEvent {vtable 0x5C2524, event 0x11, type 0xD, data0 0, data1 the building's point, data2 0}.
       The record has no destructor, so nothing runs after the call. Virtual slot 20 (0x50) of the ship takes it. */
    game::tasks::CEntityEvent record;
    record.event = 0x11;
    record.type = 0xD;
    record.data0 = 0;
    record.data1 = building->point50;
    record.data2 = 0;
    ship->CallPostEvent(&record);
    /* 0x468E50 (thiscall, one argument: the flag; ret 4) */
    reinterpret_cast<game::simulation::CTransportShip *>(ship)->SetFlagBD(static_cast<uint8_t>(flag));
    ++requestCount;
    return 1;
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
    const uint32_t targetType = target->type;
    const uint32_t buildingType = static_cast<uint32_t>(building->type);
    if (targetType == 0x20 && buildingType == 0x20) {
        AssignShipToTrade(building, target, flag);
        return;
    }
    if (targetType != 0x21 && buildingType != 0x21)
        return;
    if (static_cast<uint8_t>(flag) != 0) {
        AssignDonkeyToTrade(building, target, flag);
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
        AssignDonkeyToTrade(building, target, 0);
        return;
    }
    if (AssignDonkeyToTrade(building, target, 0) != 0)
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
        if (pile == nullptr)
            continue; /* bug of the original fixed: it read the missing pile */
        game::roles::piles::CTradePileRole *const role = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);

        /* virtual slot 10 of the pile: 0 means the pile has no work */
        if (static_cast<int32_t>(pile->GetAmountByte()) == 0) {
            if (role->State() == 2) {
                role->SetState(0);
                pile->RegisterForLogicUpdate(1);
                pile->pileKind = 0;
            }
        }
        if (role->State() == 0) {
            const int32_t slot10 = static_cast<int32_t>(pile->GetAmountByte());
            if (slot10 > 0 && secondaryTargetId == 0)
                role->SetState(2);
        }
        const uint32_t slot10Again = pile->GetAmountByte();
        if (slot10Again == 0) {
            eaxLeft = 0;
        } else {
            const uint32_t slot15 = pile->GetPileKind();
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
        if (pile == nullptr)
            continue; /* bug of the original fixed: it read the missing pile */
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        const uint32_t state = tradeRole->State();
        const bool stateOk = (flag != 0) ? (state == 3) : (state == 1);
        if (!stateOk)
            continue;
        /* virtual slot 15 of the pile is the index it serves */
        const uint32_t value = pile->GetPileKind();
        if (static_cast<int32_t>(value) == index)
            sum += pile->reservedRoomCount;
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
        if (pile == nullptr)
            continue; /* bug of the original fixed: it read the missing pile */
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        const uint32_t state = tradeRole->State();
        const bool stateOk = (flag != 0) ? (state == 3) : (state == 1);
        if (!stateOk)
            continue;
        /* virtual slot 15 of the pile is the index it serves */
        const uint32_t value = pile->GetPileKind();
        if (static_cast<int32_t>(value) == index)
            sum += static_cast<int32_t>(tradeRole->Counter());
    }
    return sum;
}

/* 0x441F00 (thiscall, two stack arguments: the building, which the original never reads, and the index; ret 8; answers al). See the
   header. The shortfall (table201[index] read after the calls, less SumCountersForIndex and CountPilesForIndex with flag 1) is taken by
   the idle piles of pileIds (State 0). Each pile: a pile object (kind 0x10; bug of the original fixed: a missing one is skipped, the original read
   its role at address 0x58), the cell's tile word (Landscape TileIds at CellIndex), the record at 0x9040FC (high word: the sector, 0 = none), the sector object
   (0x7798A4) and its AINode::KindLink for the index (must be nonzero). Room = 8 - reservedRoomCount - slot 10 - Counter(), the reservedRoomCount read first;
   the room is cut to the shortfall left; a zero room skips the pile before slot 15 is read. Slot 15 must be zero. Then the pile's kind byte
   (+0x44) becomes the index, SetState(3), SetCounter(Counter + room), RegisterForLogicUpdate(1). The sum 0x43DEE0 is called and its result
   dropped (it runs for its side effects). The name is a guess. The EH frame of the original: none. */
bool CTradingBuildingRole::AssignIdlePilesForIndex(game::simulation::CBuilding *building, int32_t index)
{
    (void)building;
    if (index < 0 || index >= 0x2B)
        return false;
    if (table201[index] == 0)
        return false;
    /* 0x43DEE0 (thiscall, one argument: the index; ret 4): called for its side effects, its result is not used here */
    (void)S4R_SumMatchedSlots43DEE0(this, index);
    const int32_t countPiles = CountPilesForIndex(index, 1);
    const int32_t sumCounters = SumCountersForIndex(index, 1);
    /* table201 is read again here, after the calls, as the original does */
    int32_t remaining = static_cast<int8_t>(table201[index]) - sumCounters - countPiles;
    if (remaining <= 0)
        return false;

    bool taken = false;
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        if (pile == nullptr)
            continue; /* bug of the original fixed: it read the missing pile */
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        if (tradeRole->State() != 0)
            continue;

        /* the sector of the pile's cell: the cell word, the high word of the record's first dword (20 bytes each) and the sector object */
        const uint32_t cell = static_cast<uint32_t>(pile->CellIndex());
        const uint16_t cellWord = game::map::Landscape::Get().TileIds()[cell];
        const uint32_t sectorIndex = game::map::TileRecord::At(cellWord).EcoSectorIndex();
        if (sectorIndex == 0)
            continue;
        game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorIndex);
        if (S4R_AINode_KindLink(sector, static_cast<uint32_t>(index)) == 0)
            continue;

        /* the room: the byte +0x47 is read before slot 10, then slot 10 and Counter() are taken off the 8 */
        const int32_t reservedRoomCount = pile->reservedRoomCount;
        int32_t room = game::simulation::CPile::kCapacity - reservedRoomCount;
        room -= static_cast<int32_t>(pile->GetAmountByte());
        room -= static_cast<int32_t>(tradeRole->Counter());
        if (remaining < room)
            room = remaining;
        if (room == 0)
            continue;
        /* virtual slot 15 of the pile must be zero */
        if (pile->GetPileKind() != 0)
            continue;

        pile->pileKind = static_cast<uint8_t>(index);
        tradeRole->SetState(3);
        const uint32_t counter = tradeRole->Counter();
        tradeRole->SetCounter(counter + static_cast<uint32_t>(room));
        pile->RegisterForLogicUpdate(1);
        taken = true;
        remaining -= room;
    }
    return taken;
}

/* 0x442160 (thiscall, two arguments: the index, the mask; ret 8). See the header. */
int32_t CTradingBuildingRole::SetTable1D6Bits(int32_t index, int32_t mask)
{
    if (index >= 0 && index <= 0x2B)
        table1D6[index] = static_cast<int8_t>(table1D6[index] | static_cast<uint8_t>(mask));
    return index;
}

/* 0x4413A0 (thiscall, one argument: the index; ret 4). See the header. */
int32_t CTradingBuildingRole::CountBusyPilesForIndex(int32_t index)
{
    int32_t count = 0;
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        if (pile == nullptr)
            continue; /* bug of the original fixed: it read the missing pile */
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        if (tradeRole->State() != 1 && tradeRole->State() != 3)
            continue;
        if (static_cast<int32_t>(pile->GetPileKind()) == index)
            ++count;
    }
    return count;
}

/* 0x43DA60 (thiscall, two arguments: the building, the index; ret 8; answers al). See the header. */
bool CTradingBuildingRole::AssignPilesForTable180(game::simulation::CBuilding *building, int32_t index)
{
    (void)building;
    if (index < 0 || index >= 0x2B)
        return false;
    if (table180[index] == 0)
        return false;
    /* 0x43DEE0: its result is not used here */
    (void)S4R_SumMatchedSlots43DEE0(this, index);
    const int32_t countPiles = CountPilesForIndex(index, 0);
    const int32_t sumCounters = SumCountersForIndex(index, 0);
    int32_t remaining = static_cast<int8_t>(table180[index]) - sumCounters - countPiles;
    if (remaining <= 0)
        return false;

    const auto pileAt = [this](int32_t i) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        return pile;
    };
    const auto slot10 = [](game::simulation::CPile *pile) {
        return static_cast<int32_t>(pile->GetAmountByte());
    };
    const auto slot15 = [](game::simulation::CPile *pile) {
        return static_cast<int32_t>(pile->GetPileKind());
    };

    /* first: the piles of State 2 that hold the index */
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *const pile = pileAt(i);
        if (pile == nullptr) /* bug of the original fixed: it read the missing pile */
            continue;
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        if (tradeRole->State() != 2)
            continue;
        if (slot15(pile) != index)
            continue;
        (void)pile->CellIndex();    /* 0x472930: the result is not used */
        if (slot10(pile) == 0)
            continue;
        if (TestTable1D6(index, 2) & 0xFF)
            tradeRole->SetState(1);
        if (TestTable1D6(index, 8) & 0xFF)
            tradeRole->SetState(3);
        int32_t amount = slot10(pile);
        amount = amount < remaining ? slot10(pile) : remaining;    /* slot 10 is asked again */
        const uint8_t left = table180[index];
        if (left != 100) {
            remaining -= amount;
            table180[index] = static_cast<uint8_t>(left - static_cast<uint8_t>(amount));
        }
        pile->RegisterForLogicUpdate(1);
        if (TestTable1D6(index, 2) & 0xFF) {
            if (CountBusyPilesForIndex(index) >= 3)
                return true;
            if (table180[index] == 0)
                return true;
        }
    }
    if (remaining == 0)
        return true;
    if ((TestTable1D6(index, 2) & 0xFF) && CountBusyPilesForIndex(index) >= 3)
        return false;

    /* second: the piles already at State 1 or 3 that have room */
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *const pile = pileAt(i);
        if (pile == nullptr) /* bug of the original fixed: it read the missing pile */
            continue;
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        if (tradeRole->State() != 1 && tradeRole->State() != 3)
            continue;
        if (slot15(pile) != index)
            continue;
        const int32_t reservedRoomCount = pile->reservedRoomCount;
        int32_t room = game::simulation::CPile::kCapacity - reservedRoomCount;
        room -= slot10(pile);
        room -= static_cast<int32_t>(tradeRole->Counter());
        const int32_t take = remaining < room ? remaining : room;
        if (take == 0)
            continue;
        const uint32_t counter = tradeRole->Counter();
        tradeRole->SetCounter(counter + static_cast<uint32_t>(take));
        pile->RegisterForLogicUpdate(1);
        remaining -= take;
    }
    if (remaining == 0)
        return true;
    if ((TestTable1D6(index, 2) & 0xFF) && CountBusyPilesForIndex(index) >= 3)
        return false;

    /* third: the idle piles whose cell's sector links the index */
    bool taken = false;
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *const pile = pileAt(i);
        if (pile == nullptr) /* bug of the original fixed: it read the missing pile */
            continue;
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        if (tradeRole->State() != 0)
            continue;
        const uint32_t cell = static_cast<uint32_t>(pile->CellIndex());
        const uint16_t cellWord = game::map::Landscape::Get().TileIds()[cell];
        const uint32_t sectorIndex = game::map::TileRecord::At(cellWord).EcoSectorIndex();
        game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorIndex);
        if (S4R_AINode_KindLink(sector, static_cast<uint32_t>(index)) == 0)
            continue;
        const int32_t reservedRoomCount = pile->reservedRoomCount;
        int32_t room = game::simulation::CPile::kCapacity - reservedRoomCount;
        room -= slot10(pile);
        room -= static_cast<int32_t>(tradeRole->Counter());
        const int32_t take = remaining < room ? remaining : room;
        if (take == 0)
            continue;
        pile->pileKind = static_cast<uint8_t>(index);
        tradeRole->SetState((TestTable1D6(index, 2) & 0xFF) ? 1 : 3);
        const uint32_t counter = tradeRole->Counter();
        tradeRole->SetCounter(counter + static_cast<uint32_t>(take));
        pile->RegisterForLogicUpdate(1);
        taken = true;
        if (table180[index] != 100)
            remaining -= take;
        if (CountBusyPilesForIndex(index) >= 3)
            return true;
        if (table180[index] == 0)
            return true;
    }
    return taken;
}

/* 0x43EA00 (thiscall, no arguments; ret 0; not virtual; answers al). See the header. The carriers: the ship of shipTargetId (kind 2 or 4; the
   IsLoadFull (0x468710) of the ship answers true: 1), the donkey of donkeyTargetId (kind 1; its task at +0x64; IsLoadFull (0x448CB0) of the task
   answers true: 1) or the cart of cartTargetId (kind 2 or 4; AllGoodsSlotsFull: 1; a missing cart clears cartTargetId and hasCartTarget and answers 0).
   The byte that picks the word of the piles is the ship's +0xBD, the task's +0x68 or the cart's +0x13D (read before its test, as the
   original does): secondaryTargetId when it is nonzero, else primaryTargetId. Field278 with a null or other-kind object leaves the ship null, and the
   word is primaryTargetId. The branch on hasDonkeyTarget (the donkey) comes before the branch on hasCartTarget (the cart), and hasCartTarget is set whenever the cart
   branch is reached (both zero answers 0 at once). A footprint with no piles (a signed count of 0 or less) answers 1. Each pile: slot 15
   gives the index, its role must be in state 1, and table1D6 and table1AB must be nonzero at the index. Then the carrier test (hasShipTarget: the
   ship with CanAcceptKey (0x468670, index); else hasDonkeyTarget: the donkey's task with CanAcceptKind (0x448C10, index); else hasCartTarget: the cart's CanAcceptGoods),
   then TargetKindShortfall (0x43E710; the word and the index) must be nonzero. Then the pile's slot 10 and byte +0x47 are added, and when
   Counter() is nonzero the pile's sector (its cell word, 0x681DFC, and the record at 0x9040FC) gives a link word (AINode::KindLink with
   slot 15); when that word is not less than the Counter() the Counter() is added. The answer is true when the sum is zero. The name is a
   guess. The EH frame of the original: none (no try block). */
bool CTradingBuildingRole::IsDispatchDue()
{
    game::simulation::ObjectBase *ship = nullptr;
    game::simulation::ObjectBase *cart = nullptr;
    uint32_t word = 0;

    if (hasShipTarget != 0) {
        game::simulation::ObjectBase *const obj = TradingObjectAt(static_cast<uint32_t>(shipTargetId));
        if (obj != nullptr && (TradingKindOf(obj) == 2 || TradingKindOf(obj) == 4)) {
            ship = obj;
            const uint8_t flagBD = static_cast<game::simulation::CTransportShip *>(obj)->signedCountMode;
            /* CTransportShip::IsLoadFull (0x468710): true when the ship's record list is full */
            if (reinterpret_cast<game::simulation::CTransportShip *>(obj)->IsLoadFull())
                return true;
            word = (flagBD != 0) ? secondaryTargetId : primaryTargetId;
        } else {
            word = primaryTargetId;
        }
    } else {
        if (hasDonkeyTarget == 0 && hasCartTarget == 0)
            return false;
        if (hasDonkeyTarget != 0) {
            game::simulation::ObjectBase *donkey = TradingObjectAt(static_cast<uint32_t>(donkeyTargetId));
            if (donkey == nullptr || TradingKindOf(donkey) != 1)
                return false; /* bug of the original fixed: it read the missing donkey */
            game::roles::settlers::CDonkeyRole *const task = DonkeyTaskOf(donkey);
            const uint8_t flag68 = task->entries[1].byte08;
            /* CDonkeyRole::IsLoadFull (0x448CB0): the task's test, true when the carry is full */
            if (task->IsLoadFull())
                return true;
            word = (flag68 != 0) ? secondaryTargetId : primaryTargetId;
        } else {
            /* hasCartTarget is set here: the branch with both flags zero answered above */
            game::simulation::ObjectBase *const obj = TradingObjectAt(static_cast<uint32_t>(cartTargetId));
            if (obj == nullptr || (TradingKindOf(obj) != 2 && TradingKindOf(obj) != 4)) {
                cartTargetId = 0;
                hasCartTarget = 0;
                return false;
            }
            cart = obj;
            const uint8_t flag13D = reinterpret_cast<game::simulation::CCart *>(obj)->flag13D;
            if (reinterpret_cast<game::simulation::CCart *>(obj)->AllGoodsSlotsFull())
                return true;
            word = (flag13D != 0) ? secondaryTargetId : primaryTargetId;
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
        if (pile == nullptr) /* bug of the original fixed: it read the missing pile */
            continue;
        /* slot 15 (the index), then the role (+0x58), which the original reads after that call */
        const int32_t value = static_cast<int32_t>(pile->GetPileKind());
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        if (tradeRole->State() != 1)
            continue;
        if (table1D6[value] == 0 || table1AB[value] == 0)
            continue;

        /* the carrier test, with the flags read again here as the original does (the ship, the donkey or the cart) */
        bool carrierOk = true;
        if (hasShipTarget != 0) {
            if (ship != nullptr)
                carrierOk = reinterpret_cast<game::simulation::CTransportShip *>(ship)->CanAcceptKey(static_cast<uint32_t>(value));
        } else if (hasDonkeyTarget != 0) {
            game::simulation::ObjectBase *donkey = TradingObjectAt(static_cast<uint32_t>(donkeyTargetId));
            if (donkey != nullptr && TradingKindOf(donkey) == 1) {
                game::roles::settlers::CDonkeyRole *const task = DonkeyTaskOf(donkey);
                /* CDonkeyRole::CanAcceptKind (0x448C10): the index has room in the carry */
                carrierOk = task->CanAcceptKind(value);
            }
        } else if (hasCartTarget != 0) {
            carrierOk = reinterpret_cast<game::simulation::CCart *>(cart)->CanAcceptGoods(value);
        }
        if (!carrierOk)
            continue;

        /* TargetKindShortfall (0x43E710): the role's KindShortfall of the target */
        if (TargetKindShortfall(word, value) == 0)
            continue;

        const uint32_t slot10 = pile->GetAmountByte();
        sum += slot10 + pile->reservedRoomCount;
        if (tradeRole->Counter() == 0)
            continue;

        /* the sector of the pile's cell: the cell word, the high word of the record's first dword (20 bytes each) and the sector object */
        const uint32_t cell = static_cast<uint32_t>(pile->CellIndex());
        const uint16_t cellWord = game::map::Landscape::Get().TileIds()[cell];
        const uint32_t sectorIndex = game::map::TileRecord::At(cellWord).EcoSectorIndex();
        game::ecosector::CEcoSector *const sector = game::ecosector::CEcoSectorManager::SectorSlot(sectorIndex);
        const uint32_t slot15Again = pile->GetPileKind();
        const uint32_t link = S4R_AINode_KindLink(sector, slot15Again);
        if (static_cast<int32_t>(link) < static_cast<int32_t>(tradeRole->Counter()))
            continue;
        sum += tradeRole->Counter();
    }
    return sum == 0;
}

/* 0x43DF80 (thiscall, one argument: the index; ret 4; returns the sum; not virtual). See the header. The name is a guess. Each trade
   pile of pileIds (footprint tradePileCount of them): the object must be a pile (kind 0x10; bug of the original fixed: a missing one is
   skipped, the original read it). The role (+0x58) is read before the first virtual call. Order of the steps: slot 15 gives the value,
   TestTable1D6 (value, mask 8) must hold, the State must be 3, slot 15 is read again and must equal the index, then slot 10 is added. */
int32_t CTradingBuildingRole::SumAmountsForIndex(int32_t index)
{
    if (index < 0 || index >= 0x2B)
        return 0;
    int32_t sum = 0;
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        if (pile == nullptr)
            continue; /* bug of the original fixed: it read the missing pile */
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        const uint32_t value = pile->GetPileKind();
        if (TestTable1D6(static_cast<int32_t>(value), 8) == 0)
            continue;
        if (tradeRole->State() != 3)
            continue;
        const uint32_t valueAgain = pile->GetPileKind();
        if (static_cast<int32_t>(valueAgain) != index)
            continue;
        sum += static_cast<int32_t>(pile->GetAmountByte());
    }
    return sum;
}

/* 0x43E030 (thiscall, one argument: the index; ret 4; not virtual). The twin of SumAmountsForIndex (0x43DF80) with the State 4 test in
   place of State 3: the sum of the slot 10 values of the trade piles (pileIds, footprint tradePileCount of them) whose object is a pile
   (kind 0x10), whose slot 15 value passes TestTable1D6 (mask 8), whose State is 4 and whose slot 15 value equals the index. 0 when the
   index is outside 0..0x2A. Its callers (0x43FA17 and 0x44041E) compare the sum with 0x10. The name is a guess. */
int32_t CTradingBuildingRole::SumAmountsForIndexState4(int32_t index)
{
    if (index < 0 || index >= 0x2B)
        return 0;
    int32_t sum = 0;
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        if (pile == nullptr)
            continue; /* bug of the original fixed: it read the missing pile */
        /* the role (+0x58) is read before the first virtual call, as the original does */
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        const uint32_t value = pile->GetPileKind();
        if (TestTable1D6(static_cast<int32_t>(value), 8) == 0)
            continue;
        if (tradeRole->State() != 4)
            continue;
        const uint32_t valueAgain = pile->GetPileKind();
        if (static_cast<int32_t>(valueAgain) != index)
            continue;
        sum += static_cast<int32_t>(pile->GetAmountByte());
    }
    return sum;
}

/* 0x441150 (thiscall, three stack arguments: the key, the count, the flag (read as a byte); ret 0xC; not virtual). The value of the key is
   CellRecordMap::Find(key, the dword of the owner's player at 0x7D19B4). First pass (flag zero only): the first pile whose slot 15 value is
   that value takes min(count, room) items, room = 8 - reservedRoomCount - slot 10 - Counter(); when that is not zero, AddAmount(1) runs once per item,
   RegisterForLogicUpdate(1) runs on the pile and the result is count minus the placed amount. Second pass: for each pile whose role is
   accepted (flag zero: State 0; flag set: State 5 or 1, or State 0 while secondaryTargetId is zero) and whose slot 10 is zero, with room for the
   amount min(count, 8) (signed compare with 8 - slot 10), the pile's byte +0x44 becomes the low byte of the value and its role gets
   SetState(2); then min-of-8 items are added (AddAmount(1) each; none when the count is zero, which skips the pile), RegisterForLogicUpdate(1)
   runs and the result is count minus the placed amount. Else the result is count. The eax of the original is the amount LEFT: the caller
   subtracts it (SweepDonkeyTarget, ServeShipPiles, ServeCarrierGoods). The EH frame: none. The name is a guess. */
int32_t CTradingBuildingRole::PlaceKeyOnPiles(int32_t key, int32_t count, uint32_t flag)
{
    const uint8_t flagByte = static_cast<uint8_t>(flag);
    game::simulation::ObjectBase *const owner = TradingObjectAt(ownerId);
    const uint32_t playerEntry = static_cast<uint32_t>(game::CPlayerManager::Info(static_cast<int>(owner->Player())).race);
    const uint32_t found = game::map::CellRecordMap::Find(static_cast<uint32_t>(key), playerEntry);

    /* first pass: the pile with the value takes what it has room for (only when the flag is zero) */
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        if (pile == nullptr)
            continue; /* bug of the original fixed: it read the missing pile */
        /* the role (+0x58) is read before the virtual calls, as the original does */
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        const uint32_t value = pile->GetPileKind();
        if (value != found || flagByte != 0)
            continue;
        (void)pile->CellIndex(); /* 0x472930: the original calls it and drops the result */
        const int32_t reservedRoomCount = static_cast<int32_t>(pile->reservedRoomCount); /* read before the slot 10 call */
        const int32_t slot10 = static_cast<int32_t>(pile->GetAmountByte());
        const int32_t room = game::simulation::CPile::kCapacity - reservedRoomCount - slot10 - static_cast<int32_t>(tradeRole->Counter());
        const int32_t placed = (count >= room) ? room : count;
        if (placed != 0) {
            for (int32_t n = 0; n < placed; ++n)
                pile->AddAmount(1);
            pile->RegisterForLogicUpdate(1);
            return count - placed;
        }
    }

    /* second pass: the first accepted pile with room takes up to eight items */
    for (int32_t i = 0; i < static_cast<int8_t>(footprint->tradePileCount); ++i) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[i]));
        if (pile != nullptr && static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        if (pile == nullptr)
            continue; /* bug of the original fixed: it read the missing pile */
        game::roles::piles::CTradePileRole *const tradeRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        bool accepted;
        if (flagByte == 0) {
            accepted = (tradeRole->State() == 0);
        } else {
            const uint32_t state = tradeRole->State();
            accepted = (state == 5) || (state == 1) || (secondaryTargetId == 0 && tradeRole->State() == 0);
        }
        const int32_t slot10 = static_cast<int32_t>(pile->GetAmountByte());
        const int32_t amount = (count > game::simulation::CPile::kCapacity) ? game::simulation::CPile::kCapacity : count;
        const bool hasRoom = (game::simulation::CPile::kCapacity - slot10) >= amount;
        if (!accepted || !hasRoom)
            continue;
        /* the second slot 10 call: a pile with work left is passed over */
        if (pile->GetAmountByte() != 0)
            continue;

        int32_t placedHere;
        if (count >= game::simulation::CPile::kCapacity)
            placedHere = game::simulation::CPile::kCapacity;
        else if (count != 0)
            placedHere = count;
        else
            continue; /* a zero count passes the pile over */

        pile->pileKind = static_cast<uint8_t>(found);
        tradeRole->SetState(2);
        if (placedHere > 0) {
            for (int32_t n = 0; n < placedHere; ++n)
                pile->AddAmount(1);
        }
        pile->RegisterForLogicUpdate(1);
        return count - placedHere;
    }
    return count;
}

/* 0x440F30 (thiscall, no arguments; ret 0; not virtual). Run by RunFlagActions when carrierHandOverPending is set. The carrier is the object of carrierId
   (kind 2 or 4, else null) and the owner is the object of ownerId (kind 8, else null); with carrierId zero, or either one missing, nothing
   runs. Then the carrier's flag13D is cleared and pass 1 runs over the 43 kinds: the count = CountGoods(kind); when it is not zero,
   PlaceKeyOnPiles(kind, count, 0) answers the left amount and RemoveGoods(kind, count minus it) runs; CountGoods(kind) is added to the sum.
   When the sum is zero, the reset runs: SetPending138(0), carrierId and carrierHandOverPending are cleared and RefreshSectorLink runs on the carrier.
   Otherwise pass 2 runs: for each kind with a count and KindShortfall(kind) zero, the count is handed to the pile manager at the owner's
   point4C (x = low word, y = high word) in chunks of up to eight (DepositNear), each chunk removed with RemoveGoods; the sum of the
   CountGoods values is taken again, and the reset runs when it is zero. The name is a guess. */
void CTradingBuildingRole::ServeCarrierGoods()
{
    if (carrierId == 0)
        return;
    game::simulation::ObjectBase *carrier = TradingObjectAt(static_cast<uint32_t>(carrierId));
    if (carrier == nullptr || (TradingKindOf(carrier) != 2 && TradingKindOf(carrier) != 4))
        carrier = nullptr;
    game::simulation::ObjectBase *owner = TradingObjectAt(static_cast<uint32_t>(ownerId));
    if (owner == nullptr || TradingKindOf(owner) != 8)
        owner = nullptr;
    if (carrier == nullptr || owner == nullptr)
        return;

    game::simulation::CCart *const cart = reinterpret_cast<game::simulation::CCart *>(carrier);
    game::simulation::CBuilding *const building = static_cast<game::simulation::CBuilding *>(owner);
    game::simulation::ClearFlag13D(cart); /* 0x462C90 */

    /* pass 1 */
    int32_t sum = 0;
    for (int32_t kind = 0; kind < 0x2B; ++kind) {
        const int32_t count = cart->CountGoods(kind);
        if (count != 0) {
            const int32_t left = PlaceKeyOnPiles(kind, count, 0);
            cart->RemoveGoods(kind, count - left);
        }
        sum += cart->CountGoods(kind);
    }
    if (sum == 0) {
        cart->SetPending138(0);
        carrierId = 0;
        carrierHandOverPending = 0;
        cart->RefreshSectorLink();
        return;
    }

    /* pass 2 */
    sum = 0;
    for (int32_t kind = 0; kind < 0x2B; ++kind) {
        const int32_t count = cart->CountGoods(kind);
        if (count != 0 && KindShortfall(kind) == 0) {
            int32_t remaining = count;
            do {
                const int32_t chunk = (remaining > game::simulation::CPile::kCapacity) ? game::simulation::CPile::kCapacity : remaining;
                const int32_t point = building->point4C;
                game::simulation::CPileManager::Instance()->DepositNear(point & 0xFFFF, point >> 16, kind, chunk);
                cart->RemoveGoods(kind, chunk);
                remaining -= chunk;
            } while (remaining != 0);
        }
        sum += cart->CountGoods(kind);
    }
    if (sum == 0) {
        cart->SetPending138(0);
        carrierId = 0;
        carrierHandOverPending = 0;
        cart->RefreshSectorLink();
    }
}

/* 0x4417C0 (thiscall, one argument: the id; ret 4; not virtual). The id goes to donkeyTargetId and hasDonkeyTarget is set. The donkey is the object of the
   id (kind 1, else null) and its task (+0x64, a CDonkeyRole, read as the original does). When the task's GetDwordAt40 is nonzero, nothing
   more runs. Else: the task's old ReturnField38 goes to SetPtrAt34, the owner's id to SetField38, SetOwnerValue(2) runs, KeyPairAdd(this,
   the donkey's id, 2, the task's byte +0x68) runs, the donkey gets virtual slot 20 with a CEntityEvent {vtable 0x5C2524, event 0x0A, type 0,
   data0 0, data1 0, data2 the owner's id}, and 0x449790 (the task, flag 1; raw) runs. The eax the original leaves (the GetDwordAt40 value,
   or 0x449790's) is not reproduced: the caller SweepDonkeyTarget returns it, and its caller RunFlagActions does not read it. The EH frame
   of the original (no catch block) is not reproduced. The name is a guess. */
void CTradingBuildingRole::SetDonkeyTarget(uint32_t id)
{
    donkeyTargetId = static_cast<int32_t>(id);
    hasDonkeyTarget = 1;
    game::simulation::ObjectBase *donkey = TradingObjectAt(id);
    if (donkey == nullptr || TradingKindOf(donkey) != 1)
        donkey = nullptr;
    game::roles::settlers::CDonkeyRole *const task = DonkeyTaskOf(donkey);

    if (game::tasks::GetDwordAt40(task) != 0)
        return;
    const int32_t old38 = task->ReturnField38();
    game::tasks::SetPtrAt34(task, static_cast<uint32_t>(old38));
    task->SetField38(static_cast<uint32_t>(ownerId));
    game::tasks::SetOwnerValue(task, 2u);
    const uint8_t flag68 = task->entries[1].byte08;
    const uint16_t word = donkey->id;
    game::tasks::KeyPairAdd(this, word, 2u, flag68);

    game::tasks::CEntityEvent record;
    record.event = 0x0A;
    record.type = 0;
    record.data0 = 0;
    record.data1 = 0;
    record.data2 = static_cast<int32_t>(ownerId);
    donkey->CallPostEvent(&record);
    /* 0x449790 (CDonkeyRole::SetTaskFlag): the task gets the flag 1 */
    task->SetTaskFlag(1);
}

/* 0x43F440 (thiscall, no arguments; ret 0; not virtual; answers al): true when requestCount is positive, the count of the ships that
   AssignShipToTrade gave to this role. The original is called with the target's role in ecx. */
bool CTradingBuildingRole::HasShipAssigned()
{
    return requestCount > 0;
}

/* 0x43E710 (static, two arguments: the word, the index; ret 8; the ecx of the original is not read; returns eax). See the header. The
   name is a guess. A word of 0 answers 0. The object of the word is the target when it is of kind 8; the role's KindShortfall answers.
   Bug of the original fixed: a missing target or one of another kind had its role read at address 0x58; here it answers 0. */
int32_t CTradingBuildingRole::TargetKindShortfall(uint32_t word, int32_t index)
{
    if (word == 0)
        return 0;
    game::simulation::ObjectBase *obj = TradingObjectAt(word);
    if (obj == nullptr || TradingKindOf(obj) != 8)
        return 0;
    game::roles::buildings::CTradingBuildingRole *const role =
        reinterpret_cast<game::roles::buildings::CTradingBuildingRole *>(static_cast<game::simulation::CBuilding *>(obj)->role);
    return role->KindShortfall(index);
}

/* 0x441430 (thiscall, one argument: the flag, its low byte; ret 4; not virtual). See the header. The target is the object of primaryTargetId when it
   is of kind 8 (else null). The amount of an index is the table1AB value (flag 0) or SumAmountsForIndex (0x43DF80, flag nonzero); an amount that is not
   positive is skipped. Without a target the amount is added. With one, the target role's KindShortfall must be nonzero and TestTable1D6
   (mask 2 for flag 0, else 8) must hold; then the table1AB value of the index is added (not the amount). */
int32_t CTradingBuildingRole::SumTradeAmounts(uint8_t flag)
{
    game::simulation::ObjectBase *target = nullptr;
    if (primaryTargetId != 0) {
        target = TradingObjectAt(primaryTargetId);
        if (target == nullptr || TradingKindOf(target) != 8)
            target = nullptr;
    }

    int32_t sum = 0;
    for (int32_t index = 0; index < 0x2B; ++index) {
        /* SumAmountsForIndex (0x43DF80) */
        const int32_t amount = (flag == 0) ? static_cast<int8_t>(table1AB[index])
                                           : SumAmountsForIndex(index);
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
    if (primaryTargetId == 0 && secondaryTargetId == 0)
        return 0;
    game::simulation::ObjectBase *const owner = TradingObjectAt(ownerId);
    if (owner == nullptr || TradingKindOf(owner) != 8)
        return 0;
    if (S4R_ObjectTaskArm_PendingOrCellIdFour(this, owner) != 0)
        return 3;
    if (S4R_ObjectTaskArm_CellObjectIdOf(this, owner) != 0)
        return 2;
    if (owner->type != 0x20)
        return 0;
    if (primaryTargetId != 0 && TradingObjectAt(primaryTargetId)->type == 0x20)
        return 1;
    if (secondaryTargetId != 0 && TradingObjectAt(secondaryTargetId)->type == 0x20)
        return 1;
    return 0;
}

/* 0x43ED70 (thiscall, one argument: the building; ret 4; not virtual). See the header. The eax at the ret is kept: the early exits leave
   the building's flags (+0x14) or its role (+0x58) in eax, and the last call (0x43E3D0) leaves its own result. */
uint32_t CTradingBuildingRole::SweepTargetsForBuilding(game::simulation::CBuilding *building)
{
    if (building->HasNoFlag(game::simulation::ObjectFlags::Working))
        return Bits(building->flags);

    const uint32_t roleValue = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(building->role));
    if (building->role->hasTarget == 0 && building->type != 0x21)
        return roleValue;

    for (int32_t index = 0; index < 0x2B; ++index) {
        if (table1D6[index] == 0)
            continue;
        /* 0x43DA60 (its answer is not used here) */
        AssignPilesForTable180(building, index);
        /* 0x441F00 (AssignIdlePilesForIndex; its answer is not used here) */
        AssignIdlePilesForIndex(building, index);
        if (primaryTargetId == 0)
            continue;
        /* 0x43DEE0 (thiscall, one argument: the index; ret 4; rebuilt in CInputProcessor_Slots.cpp) */
        const int32_t sum = static_cast<int32_t>(S4R_SumMatchedSlots43DEE0(this, index));
        /* 0x43E160 (the index, 0) */
        const int32_t second = CountPilesForIndex(index, 0);
        if (sum <= 0 && second <= 0)
            continue;
        game::simulation::ObjectBase *const target = TradingObjectAt(primaryTargetId);
        if (target->HasNoFlag(game::simulation::ObjectFlags::Working))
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
    if (secondaryTargetId != 0) {
        game::simulation::ObjectBase *const target = TradingObjectAt(secondaryTargetId);
        if (target != nullptr && TradingKindOf(target) == 8) {
            game::roles::buildings::CTradingBuildingRole *const targetRole =
                reinterpret_cast<game::roles::buildings::CTradingBuildingRole *>(static_cast<game::simulation::CBuilding *>(target)->role);
            game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
            if (owner == nullptr || TradingKindOf(owner) != 8)
                owner = nullptr;
            /* 0x4419C0 on the target's role with the owner's id word (+0x08). Bug of the original fixed: it read a missing owner */
            if (owner != nullptr)
                targetRole->ClearWord17EIfEquals(owner->id);
        }
    }
    primaryTargetId = 0;
}

/* 0x4419C0 (thiscall, one argument: the id; ret 4; not virtual). See the header. */
void CTradingBuildingRole::ClearWord17EIfEquals(uint32_t id)
{
    if (secondaryTargetId == id)
        secondaryTargetId = 0;
}

/* 0x4419E0 (thiscall, one argument: the id; ret 4; not virtual). See the header. The eax left at the ret is not reproduced (void). */
void CTradingBuildingRole::SetWord17EIfZero(uint32_t id)
{
    if (secondaryTargetId != 0)
        return;
    secondaryTargetId = static_cast<uint16_t>(id);
    game::simulation::ObjectBase *const owner = TradingObjectAt(ownerId);
    if (owner != nullptr && TradingKindOf(owner) == 8 && owner->HasFlag(game::simulation::ObjectFlags::Selected))
        DrawIconLinks();
}

/* 0x441EA0 (thiscall, one argument: the index; ret 4; not virtual). See the header. The original's eax at the ret (the 16 of 0x441E90
   on the early exit, else the address of table22C[index]) is not reproduced: the only caller (CInternationalTrader::ReleaseObject) ignores it. */
void CTradingBuildingRole::UpdateShortfallForIndex(uint32_t index)
{
    const int32_t i = static_cast<int32_t>(index);
    const int32_t sum = SumAmountsForIndex(i) + static_cast<int8_t>(table22C[i]);
    /* ShortfallLimit is 0x441E90 (thiscall, no arguments; mov eax, 0x10; ret), read twice on the path as the original does */
    const int32_t limit = ShortfallLimit();
    if (sum < limit) {
        const int32_t diff = ShortfallLimit() - sum;
        table201[i] = static_cast<uint8_t>(diff);
        /* 0x442160: table1D6[index] |= 8 */
        SetTable1D6Bits(i, 8);
        table22C[i] = static_cast<uint8_t>(table22C[i] + diff);
    }
}

/* 0x440140 (static; one stack argument: the building; ret 4; ecx unused; answers al; not virtual). See the header. The listing reads the
   object's kind before its null test; bug of the original fixed: a nonzero cell word of a missing object answers false here. */
bool CTradingBuildingRole::CellHoldsDonkey(game::simulation::CBuilding *building)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t cell = static_cast<uint32_t>(building->point4C >> 16) * width
                          + (static_cast<uint32_t>(building->point4C) & 0xFFFFu);
    const uint16_t word = game::map::Landscape::Get().CellWords()[cell];
    if (word == 0)
        return false;
    game::simulation::ObjectBase *const obj = game::simulation::CObjectList::Instance()[word];
    if (obj == nullptr || TradingKindOf(obj) != 1)
        return false;
    return obj->type == 0x3C;
}

/* the byte +0xBD of a ship (the ship is a CTransportShip; the byte is read at each point the original reads it) */
static uint8_t ShipByteBD(const game::simulation::ObjectBase *ship)
{
    return reinterpret_cast<const game::simulation::CTransportShip *>(ship)->signedCountMode;
}

/* 0x43F860 (thiscall, no arguments; ret 0; not virtual). Choice 1 of RunOwnerRoleAction. Nothing runs unless hasShipTarget is set, the ship
   of shipTargetId is of kind 2 or 4, and the footprint has trade piles (tradePileCount, signed, above zero). The owner (ownerId, kind 8, else
   null) is read once. Each trade pile (pileIds; the object must be a pile of kind 0x10, else null) gives its virtual slot 15 value (the table
   index) and its slot 10 value less its byte +0x46 (surplusAmount, signed). With the ship's byte +0xBD zero the amount is table1AB[index] and the
   target is primaryTargetId; else the amount is table22C[index] and the target is secondaryTargetId. The index needs a positive amount, surplusAmount > 0, and
   0x43E710 (target, index) nonzero. The flag: with +0xBD zero it is State == 1; else State == 3 when the ship's dword +0x120 is 1 and
   State == 4 when it is 2, and it also needs the 0x4B1060 answer (list2AC, the owner's id, the target, the index) and one of 0x43DF80
   (index) == 0x10, 0x43E030 (index) == 0x10, or 0x4687A0 (ship, index) nonzero. The flag must be set, 0x468670 (ship, index) nonzero and
   0x468710 (ship) zero. count = min(surplusAmount, amount) (signed); State 4: count = Field10; State 3: count = min(count, 0x441BA0 (this, secondaryTargetId's
   building of kind 8 or null)) (signed). The ship's 0x468580 (ship, index, count) answers the leftover (not the amount taken); the placed
   amount (count minus the leftover) goes to the pile's TakeAmount; when the pile's slot 10 is nonzero and +0xBD is zero, the role gets SetState(3). With +0xBD zero,
   table1AB[index] loses the rest (its low byte, unless it is 100) and the walk goes on. Else table22C[index] loses the rest, and when the
   ship's dword +0x120 is 1 the role of secondaryTargetId's building gets 0x441A20 (ownerId, index, count) and 0x441AC0 (count), and this role gets
   0x441AC0 (count). Bug of the original fixed: a missing pile (and, with +0xBD set, a missing owner or target building) was read
   through a null pointer. The name is a guess. */
void CTradingBuildingRole::ServeShipPiles()
{
    if (hasShipTarget == 0)
        return;
    game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
    if (owner == nullptr || TradingKindOf(owner) != 8)
        owner = nullptr;
    game::simulation::ObjectBase *const ship = TradingObjectAt(static_cast<uint32_t>(shipTargetId));
    if (ship == nullptr || (TradingKindOf(ship) != 2 && TradingKindOf(ship) != 4))
        return;
    const int32_t pileCount = static_cast<int8_t>(footprint->tradePileCount);
    if (pileCount <= 0)
        return;

    for (int32_t pileNo = 0; pileNo < pileCount; ++pileNo) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[pileNo]));
        if (pile != nullptr && TradingKindOf(pile) != 0x10)
            pile = nullptr;
        if (pile == nullptr)
            continue;
        game::roles::piles::CTradePileRole *const role = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        const int32_t tableIndex = static_cast<int32_t>(pile->GetPileKind());
        const int32_t claimedItemCount = static_cast<int32_t>(pile->claimedItemCount);
        const int32_t surplusAmount = static_cast<int32_t>(pile->GetAmountByte()) - claimedItemCount;

        int32_t amount;
        uint32_t target;
        if (ShipByteBD(ship) == 0) {
            amount = static_cast<int8_t>(table1AB[tableIndex]);
            target = primaryTargetId;
        } else {
            amount = static_cast<int8_t>(table22C[tableIndex]);
            target = secondaryTargetId;
        }
        if (amount <= 0 || surplusAmount <= 0)
            continue;
        if (TargetKindShortfall(target, tableIndex) == 0)
            continue;

        uint8_t flag = 0;
        if (ShipByteBD(ship) == 0) {
            flag = (role->State() == 1) ? 1 : 0;
        } else {
            if (static_cast<game::simulation::CTransportShip *>(ship)->targetIdSelector == 1)
                flag = (role->State() == 3) ? 1 : 0;
            if (static_cast<game::simulation::CTransportShip *>(ship)->targetIdSelector == 2)
                flag = (role->State() == 4) ? 1 : 0;
            if (owner == nullptr)
                continue;
            /* 0x4B1060 (stdcall: the owner's id, the target, the index; ret 0xC) */
            const uint8_t listAnswer = S4R_MatchTradeSlotsIndex4B1060(static_cast<uint32_t>(owner->id), target, static_cast<uint32_t>(tableIndex));
            flag = static_cast<uint8_t>(flag & listAnswer);
            /* 0x4687A0 (ship, index; ret 4) is called raw */
            const bool cond = SumAmountsForIndex(tableIndex) == 0x10 ||
                              SumAmountsForIndexState4(tableIndex) == 0x10 ||
                              reinterpret_cast<game::simulation::CTransportShip *>(ship)->HasCountForKey(static_cast<uint32_t>(tableIndex));
            flag = static_cast<uint8_t>(flag & (cond ? 1 : 0));
        }
        if (flag == 0)
            continue;

        /* CanAcceptKey (0x468670) and IsLoadFull (0x468710) of the ship */
        if (static_cast<game::simulation::CTransportShip *>(ship)->CanAcceptKey(tableIndex) == 0)
            continue;
        if (static_cast<game::simulation::CTransportShip *>(ship)->IsLoadFull() != 0)
            continue;

        int32_t count = (surplusAmount < amount) ? surplusAmount : amount;
        if (role->State() == 4)
            count = static_cast<int32_t>(role->Field10());
        if (role->State() == 3) {
            game::simulation::ObjectBase *t = TradingObjectAt(secondaryTargetId);
            if (t == nullptr || TradingKindOf(t) != 8)
                t = nullptr;
            const int32_t m = SumMatchedPileSlot10(t);
            if (m < count)
                count = m;
        }

        /* 0x468580 (ship, index, count; ret 8; not rebuilt) answers the leftover (its eax is what the original leaves); the placed amount is
           count minus it, and the pile's TakeAmount (0x41A560; the amount; ret 4) takes that */
        const int32_t leftover = static_cast<int32_t>(reinterpret_cast<game::simulation::CTransportShip *>(ship)->AddCountForKey(static_cast<uint32_t>(tableIndex), static_cast<uint32_t>(count)));
        const int32_t placed = count - leftover;
        pile->TakeAmount(placed);
        const uint8_t placedLow = static_cast<uint8_t>(placed);

        /* the pile's slot 10 again: when nonzero and the ship's byte +0xBD is zero, the role's state becomes 3 (0x41CAC0, SetState) */
        if (pile->GetAmountByte() != 0 && ShipByteBD(ship) == 0)
            role->SetState(3u);

        if (ShipByteBD(ship) == 0) {
            if (table1AB[tableIndex] != 0x64)
                table1AB[tableIndex] = static_cast<uint8_t>(table1AB[tableIndex] - placedLow);
            continue;
        }

        table22C[tableIndex] = static_cast<uint8_t>(table22C[tableIndex] - placedLow);
        if (static_cast<game::simulation::CTransportShip *>(ship)->targetIdSelector == 1) {
            game::simulation::ObjectBase *t2 = TradingObjectAt(secondaryTargetId);
            if (t2 == nullptr || TradingKindOf(t2) != 8)
                t2 = nullptr;
            if (t2 == nullptr)
                continue;
            void *const targetRole = static_cast<game::simulation::CBuilding *>(t2)->role;
            /* TakeFromPiles (0x441A20; the owner's id is not read by it), SetPileStatesFive (0x441AC0) */
            static_cast<CTradingBuildingRole *>(const_cast<void *>(targetRole))->TakeFromPiles(ownerId, tableIndex, count);
            static_cast<CTradingBuildingRole *>(const_cast<void *>(targetRole))->SetPileStatesFive(count);
            SetPileStatesFive(count);
        }
    }
}

/* 0x440280 (thiscall, no arguments; ret 0; not virtual). Choice 2 of RunOwnerRoleAction. Runs only when hasDonkeyTarget is set. Like ServeShipPiles,
   but the carrier is the donkey of donkeyTargetId (kind 1, else null) and its task (the dword +0x64, a CDonkeyRole; read as the original does). The
   task's entries[1].byte08 selects table22C (set) or table1AB (clear); with byte08 clear the flag is State == 1, else swapPositionSource selects State 3
   (1) or State 4 (2). The flag also needs the 0x4B1060 answer (list2AC, the owner's id, the target, the index) and 0x43DF80 (index) == 0x10,
   or 0x43E030 (index) == 0x10, or 0x448D20 (task, index) nonzero; then 0x448C10 (task, index) must be nonzero. The count is min(surplusAmount, amount),
   Field10 when the state is 4, and min with 0x441BA0 (secondaryTargetId's building of kind 8 or null) when it is 3. 0x448AE0 (task, index, count) answers
   the leftover (its eax is what the original leaves; not a count taken), so the placed amount is count minus the leftover, and the pile's
   TakeAmount takes that. With byte08 clear, table1AB[index] (unless 100) loses the placed amount and the walk goes on. Else table22C[index]
   loses it; when swapPositionSource is 1, the role of secondaryTargetId's building gets 0x441A20 (ownerId, index, count) and 0x441AC0 (count), and this gets
   0x441AC0 (count). Then, for every pile that reached this point, when its role is in state 4 and its slot 10 is above zero (signed),
   SetState(3) runs. The name is a guess. */
void CTradingBuildingRole::ServeDonkeyPiles()
{
    if (hasDonkeyTarget == 0)
        return;
    game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
    if (owner == nullptr || TradingKindOf(owner) != 8)
        owner = nullptr;
    const int32_t pileCount = static_cast<int8_t>(footprint->tradePileCount);
    if (pileCount <= 0)
        return;

    for (int32_t pileNo = 0; pileNo < pileCount; ++pileNo) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[pileNo]));
        if (pile != nullptr && TradingKindOf(pile) != 0x10)
            pile = nullptr;
        if (pile == nullptr)
            continue;
        game::roles::piles::CTradePileRole *const role = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        const int32_t tableIndex = static_cast<int32_t>(pile->GetPileKind());
        const int32_t claimedItemCount = static_cast<int32_t>(pile->claimedItemCount);
        const int32_t surplusAmount = static_cast<int32_t>(pile->GetAmountByte()) - claimedItemCount;

        /* the donkey of donkeyTargetId (kind 1); its task (the dword +0x64) is a CDonkeyRole. Bug of the original fixed: it read a
           missing donkey */
        game::simulation::ObjectBase *donkey = TradingObjectAt(static_cast<uint32_t>(donkeyTargetId));
        if (donkey != nullptr && TradingKindOf(donkey) != 1)
            donkey = nullptr;
        if (donkey == nullptr)
            return;
        game::roles::settlers::CDonkeyRole *const task =
            DonkeyTaskOf(donkey);

        int32_t amount;
        uint32_t target;
        if (task->entries[1].byte08 != 0) {
            amount = static_cast<int8_t>(table22C[tableIndex]);
            target = secondaryTargetId;
        } else {
            amount = static_cast<int8_t>(table1AB[tableIndex]);
            target = primaryTargetId;
        }
        if (amount <= 0 || surplusAmount <= 0)
            continue;
        if (TargetKindShortfall(target, tableIndex) == 0)
            continue;

        uint8_t flag = 0;
        if (task->entries[1].byte08 == 0) {
            flag = (role->State() == 1) ? 1 : 0;
        } else {
            if (owner == nullptr)
                continue;
            flag = 0;
            if (task->swapPositionSource == 1)
                flag = (role->State() == 3) ? 1 : 0;
            if (task->swapPositionSource == 2)
                flag = (role->State() == 4) ? 1 : 0;
            /* 0x4B1060 (stdcall: the owner's id, the target, the index; ret 0xC) */
            const uint8_t listAnswer = S4R_MatchTradeSlotsIndex4B1060(static_cast<uint32_t>(owner->id), target, static_cast<uint32_t>(tableIndex));
            flag = static_cast<uint8_t>(flag & listAnswer);
            /* 0x448D20 (index; ret 4; the task's method, not rebuilt) */
            const bool cond = SumAmountsForIndex(tableIndex) == 0x10 ||
                              SumAmountsForIndexState4(tableIndex) == 0x10 ||
                              reinterpret_cast<game::roles::settlers::CDonkeyRole *>(task)->HasCarried(tableIndex);
            flag = static_cast<uint8_t>(flag & (cond ? 1 : 0));
        }
        if (flag == 0)
            continue;

        /* CDonkeyRole::CanAcceptKind (0x448C10) */
        if (task->CanAcceptKind(tableIndex) == 0)
            continue;

        int32_t count = (surplusAmount < amount) ? surplusAmount : amount;
        if (role->State() == 4)
            count = static_cast<int32_t>(role->Field10());
        if (role->State() == 3) {
            game::simulation::ObjectBase *t = TradingObjectAt(secondaryTargetId);
            if (t == nullptr || TradingKindOf(t) != 8)
                t = nullptr;
            const int32_t m = SumMatchedPileSlot10(t);
            if (m < count)
                count = m;
        }

        /* 0x448AE0 (task, index, count; ret 8) answers the leftover; the placed amount is count minus it */
        const int32_t leftover = reinterpret_cast<game::roles::settlers::CDonkeyRole *>(task)->AddCarried(tableIndex, count);
        const int32_t placed = count - leftover;
        /* 0x41A560 (the pile, the placed amount; ret 4) is TakeAmount */
        pile->TakeAmount(placed);
        const uint8_t placedLow = static_cast<uint8_t>(placed);

        if (task->entries[1].byte08 == 0) {
            if (table1AB[tableIndex] != 0x64)
                table1AB[tableIndex] = static_cast<uint8_t>(table1AB[tableIndex] - placedLow);
            continue;
        }

        table22C[tableIndex] = static_cast<uint8_t>(table22C[tableIndex] - placedLow);
        if (task->swapPositionSource == 1) {
            game::simulation::ObjectBase *t2 = TradingObjectAt(secondaryTargetId);
            if (t2 == nullptr || TradingKindOf(t2) != 8)
                t2 = nullptr;
            if (t2 != nullptr) {
                void *const targetRole = static_cast<game::simulation::CBuilding *>(t2)->role;
                /* TakeFromPiles (0x441A20; the owner's id is not read by it), SetPileStatesFive (0x441AC0) */
                static_cast<CTradingBuildingRole *>(const_cast<void *>(targetRole))->TakeFromPiles(ownerId, tableIndex, count);
                static_cast<CTradingBuildingRole *>(const_cast<void *>(targetRole))->SetPileStatesFive(count);
                SetPileStatesFive(count);
            }
        }
        /* the pile's state 4 with slot 10 above zero (signed): SetState(3) (0x41CAC0; ret 4) */
        if (role->State() == 4 && static_cast<int32_t>(pile->GetAmountByte()) > 0)
            role->SetState(3u);
    }
}

/* 0x440C60 (thiscall, no arguments; ret 0; not virtual). Runs from RunFlagActions (hasCartTarget is the switch). The cart of cartTargetId (kind 2
   or 4) is the carrier; hasCartTarget is cleared when the cart is not of those kinds, and the walk stops when hasCartTarget is zero. For each trade pile
   (pileIds, the object must be a pile of kind 0x10, else null): when its role is in state 1, table1D6[index] is 2, table1AB[index] is above
   zero (signed) and surplusAmount (slot 10 less the byte +0x46, signed) is above zero, 0x43E710 (primaryTargetId, index) must be nonzero and 0x4617A0 (the cart,
   index) must be nonzero. Then the count is min(surplusAmount, table1AB[index]) (signed); 0x461650 (the cart; index, count; ret 8) answers the leftover,
   the placed amount (count minus the leftover) is taken from the pile (TakeAmount), and table1AB[index] loses it (its low byte; unless it is
   100). The name is a guess. */
void CTradingBuildingRole::ServeCartPiles()
{
    game::simulation::ObjectBase *const cart = TradingObjectAt(static_cast<uint32_t>(cartTargetId));
    if (cart == nullptr || (TradingKindOf(cart) != 2 && TradingKindOf(cart) != 4)) {
        hasCartTarget = 0;
    }
    if (hasCartTarget == 0)
        return;
    const int32_t pileCount = static_cast<int8_t>(footprint->tradePileCount);
    if (pileCount <= 0)
        return;

    for (int32_t pileNo = 0; pileNo < pileCount; ++pileNo) {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(TradingObjectAt(pileIds[pileNo]));
        if (pile != nullptr && TradingKindOf(pile) != 0x10)
            pile = nullptr;
        if (pile == nullptr)
            continue;
        game::roles::piles::CTradePileRole *const role = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
        const int32_t tableIndex = static_cast<int32_t>(pile->GetPileKind());
        const int32_t claimedItemCount = static_cast<int32_t>(pile->claimedItemCount);
        const int32_t surplusAmount = static_cast<int32_t>(pile->GetAmountByte()) - claimedItemCount;

        if (role->State() != 1)
            continue;
        if (table1D6[tableIndex] != 2)
            continue;
        const int32_t amount = static_cast<int8_t>(table1AB[tableIndex]);
        if (amount <= 0 || surplusAmount <= 0)
            continue;
        if (TargetKindShortfall(primaryTargetId, tableIndex) == 0)
            continue;
        /* 0x4617A0 (the cart, index; ret 4; not rebuilt; it reads the cart's table at +0xE0) */
        if (!reinterpret_cast<game::simulation::CCart *>(cart)->CanAcceptGoods(tableIndex))
            continue;

        const int32_t count = (surplusAmount < amount) ? surplusAmount : amount;
        /* 0x461650 (the cart; index, count; ret 8; not rebuilt) answers the leftover; the placed amount is count minus it */
        const int32_t leftover = reinterpret_cast<game::simulation::CCart *>(cart)->AddGoods(tableIndex, count);
        const int32_t placed = count - leftover;
        pile->TakeAmount(placed);
        const uint8_t placedLow = static_cast<uint8_t>(placed);
        if (static_cast<int8_t>(table1AB[tableIndex]) != 0x64)
            table1AB[tableIndex] = static_cast<uint8_t>(table1AB[tableIndex] - placedLow);
        /* one transfer per call: both arms of the 0x64 test lead to the epilogue (0x440DD9), not to the next pile */
        return;
    }
}

/* 0x440620 (thiscall, no arguments; ret 0; not virtual). Runs from RunFlagActions when donkeySweepPending is set. The owner (ownerId, kind 8, else
   null) and the donkey of secondDonkeyTargetId (kind 1, else null; its task is the dword +0x64, a CDonkeyRole, read as the original does). When secondDonkeyTargetId
   is zero nothing runs. flag13 is set when the task's entries[1].byte08 is set and the owner's player (the high nibble of its byte +0x20)
   differs from 0x449160 (the task's target player; raw, eax in full). Pass 1 over the 43 keys: c = CarriedCount(key); when c is nonzero,
   0x441150 (this, key, c, byte08 as a byte; ret 0xC) answers r, c becomes c - r and TakeCarried(key, c) runs. The total of CarriedCount over
   the keys is taken after that. When the total is zero: secondDonkeyTargetId and donkeySweepPending are cleared; when flag13 is set and secondaryTargetId is nonzero, the task
   runs 0x4492D0 (0; raw), WakeTarget, and 0x4417C0 (the donkey's id; raw) runs on this; otherwise 0x4492D0, WakeTarget and ReturnTargetToPrev
   run. When the total is not zero, pass 2 runs: for each key with a count and KindShortfall(key) zero, the count is handed to the pile
   manager 0x68CF60 (0x41B6F0; the donkey's position; the key; the chunk of at most eight) and taken off by TakeCarried, until none is left.
   When the second total is zero: 0x4492D0 (0), WakeTarget, secondDonkeyTargetId and donkeySweepPending are cleared, and SweepTargetsForBuilding (the owner) runs
   when flag13 is set, else ReturnTargetToPrev runs. The name is a guess. */
void CTradingBuildingRole::SweepDonkeyTarget()
{
    game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
    if (owner == nullptr || TradingKindOf(owner) != 8)
        owner = nullptr;
    if (secondDonkeyTargetId == 0)
        return;
    game::simulation::ObjectBase *donkey = TradingObjectAt(static_cast<uint32_t>(secondDonkeyTargetId));
    if (donkey != nullptr && TradingKindOf(donkey) != 1)
        donkey = nullptr;
    game::roles::settlers::CDonkeyRole *const task =
        DonkeyTaskOf(donkey);

    /* 0x449160 (thiscall, no arguments; ret 0; not rebuilt): the player of the task's target, or 0; the whole eax is compared */
    uint8_t flag13 = 0;
    if (task->entries[1].byte08 != 0) {
        const uint32_t targetPlayer = reinterpret_cast<game::roles::settlers::CDonkeyRole *>(task)->TargetPlayer();
        flag13 = (static_cast<uint32_t>(owner->Player()) != targetPlayer) ? 1 : 0;
    }

    uint32_t total = 0;
    for (int32_t index = 0; index < 0x2B; ++index) {
        int32_t c = task->CarriedCount(index);
        if (c != 0) {
            /* PlaceKeyOnPiles (0x441150) answers the count LEFT, so c minus it is the placed amount, which is taken off the task */
            const uint8_t byte08 = task->entries[1].byte08;
            c -= PlaceKeyOnPiles(index, c, byte08);
            task->TakeCarried(index, c);
        }
        total += static_cast<uint32_t>(task->CarriedCount(index));
    }

    if (total == 0) {
        secondDonkeyTargetId = 0;
        donkeySweepPending = 0;
        if (flag13 != 0 && secondaryTargetId != 0) {
            /* 0x4492D0 (thiscall, one argument: 0; ret 4; not rebuilt; eax is not read) and SetDonkeyTarget (0x4417C0) with the donkey's id */
            game::tasks::SetOwnerValue(task, 0u);
            task->WakeTarget();
            SetDonkeyTarget(static_cast<uint32_t>(donkey->id));
            return;
        }
        game::tasks::SetOwnerValue(task, 0u);
        task->WakeTarget();
        task->ReturnTargetToPrev();
        return;
    }

    uint32_t total2 = 0;
    for (int32_t index = 0; index < 0x2B; ++index) {
        int32_t c = task->CarriedCount(index);
        if (c != 0 && KindShortfall(index) == 0) {
            while (c != 0) {
                /* the chunk: c when it is at most 8 (a signed compare), else 8 */
                const int32_t chunk = (c <= game::simulation::CPile::kCapacity) ? c : game::simulation::CPile::kCapacity;
                const uint32_t point = static_cast<uint32_t>(static_cast<int>(donkey->pos));
                game::simulation::CPileManager::Instance()->DepositNear(static_cast<int32_t>(point & 0xFFFFu), static_cast<int32_t>(point) >> 16, index, chunk);
                task->TakeCarried(index, chunk);
                c -= chunk;
            }
        }
        total2 += static_cast<uint32_t>(task->CarriedCount(index));
    }
    if (total2 != 0)
        return;

    game::tasks::SetOwnerValue(task, 0u);
    task->WakeTarget();
    secondDonkeyTargetId = 0;
    donkeySweepPending = 0;
    if (flag13 != 0) {
        SweepTargetsForBuilding(static_cast<game::simulation::CBuilding *>(owner));
        return;
    }
    task->ReturnTargetToPrev();
}

/* 0x43E9C0 (thiscall, no arguments; ret 0; not virtual). See the header. */
void CTradingBuildingRole::RunOwnerRoleAction()
{
    const uint32_t choice = ChooseOwnerAction();
    if (choice == 1)
        ServeShipPiles();
    else if (choice == 2)
        ServeDonkeyPiles();
    else if (choice == 3)
        ServeCartPiles();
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

/* the total of SumCountsForKey (0x468550, thiscall, one argument: the key; ret 4; CTransportShip) for one key of a ship */
static int32_t ShipCountsForKey(game::simulation::ObjectBase *ship, int32_t key)
{
    return static_cast<int32_t>(static_cast<game::simulation::CTransportShip *>(ship)->SumCountsForKey(static_cast<uint32_t>(key)));
}

/* 0x43FC80 (thiscall, no arguments; ret 0; not virtual). Called by RunFlagActions when shipSweepPending is set. The ship of preferredShipId (kind 2 or 4,
   else null; a null ship reads address 0xBD, as the original does) and the owner (ownerId, kind 8, else null). The counts of the ship for
   the 43 keys are sent to the role (0x441150, the byte +0xBD of the ship as the third argument, read as a byte) and taken off the ship
   (0x468610 with the key and the count left). The sum of the ship's counts after that decides the rest: when it is zero, preferredShipId and
   shipSweepPending are cleared; when the owner and the ship are of another player (the high nibble of +0x20), 0x43D230 (KeyPairRemove, the ship's
   id, 1), SetDwordB8 (ship, 0) and 0x4418C0 (the ship's id) run; else SweepEntriesA, SetDwordB8 (ship, 0), requestCount is decremented and
   0x468AC0 runs on the ship. When the sum is nonzero, the second pass goes over the keys: a key with a count and no KindShortfall is
   deposited in chunks of up to eight (0x41B6F0 on the pile manager at 0x68CF60, with the owner's point at +0x4C, the key and the chunk)
   and taken off the ship (0x468610). When the second sum is zero, SetDwordB8 (ship, 0) runs, preferredShipId and shipSweepPending are cleared, and
   SweepTargetsForBuilding (the owner) runs when the players differ, else KeyPairRemove (the ship's id, 1) and 0x468AC0 run.
   The name is a guess. */
void CTradingBuildingRole::SweepShipTarget()
{
    if (preferredShipId == 0)
        return;
    game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
    if (owner == nullptr || TradingKindOf(owner) != 8)
        owner = nullptr;
    game::simulation::ObjectBase *ship = TradingObjectAt(static_cast<uint32_t>(preferredShipId));
    if (ship == nullptr || (TradingKindOf(ship) != 2 && TradingKindOf(ship) != 4))
        ship = nullptr;

    /* the players differ: the high nibble of the owner's and the ship's byte +0x20 (a null owner reads address 0x20, as the original does) */
    bool otherPlayer = false;
    if (reinterpret_cast<game::simulation::CTransportShip *>(ship)->signedCountMode != 0)
        otherPlayer = owner->Player() != ship->Player();

    uint32_t sum = 0;
    for (int32_t index = 0; index < 0x2B; ++index) {
        int32_t count = ShipCountsForKey(ship, index);
        if (count != 0) {
            /* PlaceKeyOnPiles (0x441150; the flag is the ship's byte +0xBD) answers the count LEFT; count minus it is the placed amount */
            const uint8_t shipBD = reinterpret_cast<game::simulation::CTransportShip *>(ship)->signedCountMode;
            count -= PlaceKeyOnPiles(index, count, shipBD);
            /* 0x468610 (thiscall, two arguments: the key, the count; ret 8; not rebuilt) */
            static_cast<game::simulation::CTransportShip *>(ship)->ConsumeCountForKey(static_cast<uint32_t>(index), static_cast<uint32_t>(count));
        }
        sum += static_cast<uint32_t>(ShipCountsForKey(ship, index));
    }

    if (sum == 0) {
        preferredShipId = 0;
        shipSweepPending = 0;
        if (otherPlayer) {
            /* 0x43D230 (thiscall, two arguments: the id, the value; ret 8; KeyPairRemove), 0x468BC0 (SetDwordB8, ret 4), 0x4418C0 (ret 4) */
            game::tasks::KeyPairRemove(this, ship->id, 1u);
            game::simulation::SetDwordB8(ship, 0u);
            SetShipField278(ship->id);
        } else {
            SweepEntriesA();
            game::simulation::SetDwordB8(ship, 0u);
            --requestCount;
            /* 0x468AC0 (thiscall, no arguments; ret 0; not rebuilt) */
            static_cast<game::simulation::CTransportShip *>(ship)->ResetSecondaryDispatch();
        }
        return;
    }

    uint32_t sum2 = 0;
    for (int32_t index = 0; index < 0x2B; ++index) {
        int32_t count = ShipCountsForKey(ship, index);
        if (count != 0 && KindShortfall(index) == 0) {
            while (count != 0) {
                /* the chunk: the count, at most eight (a signed compare, as the original's jle) */
                const int32_t chunk = (count <= game::simulation::CPile::kCapacity) ? count : game::simulation::CPile::kCapacity;
                const uint32_t point = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(owner)->point4C);
                game::simulation::CPileManager::Instance()->DepositNear(static_cast<int32_t>(point & 0xFFFFu), static_cast<int32_t>(point) >> 16, index, chunk);
                static_cast<game::simulation::CTransportShip *>(ship)->ConsumeCountForKey(static_cast<uint32_t>(index), static_cast<uint32_t>(chunk));
                count -= chunk;
            }
        }
        sum2 += static_cast<uint32_t>(ShipCountsForKey(ship, index));
    }
    if (sum2 != 0)
        return;

    game::simulation::SetDwordB8(ship, 0u);
    preferredShipId = 0;
    shipSweepPending = 0;
    /* the owner again (kind 8, else null) */
    game::simulation::ObjectBase *owner2 = TradingObjectAt(ownerId);
    if (owner2 == nullptr || TradingKindOf(owner2) != 8)
        owner2 = nullptr;
    if (otherPlayer) {
        SweepTargetsForBuilding(static_cast<game::simulation::CBuilding *>(owner2));
        return;
    }
    /* 0x43D230 (KeyPairRemove, the ship's id, 1) and 0x468AC0 */
    game::tasks::KeyPairRemove(this, ship->id, 1u);
    static_cast<game::simulation::CTransportShip *>(ship)->ResetSecondaryDispatch();
}

/* 0x43ED30 (thiscall, no arguments; ret 0; not virtual). See the header. */
void CTradingBuildingRole::RunFlagActions()
{
    if (shipSweepPending != 0)
        SweepShipTarget();
    if (donkeySweepPending != 0)
        SweepDonkeyTarget();
    if (carrierHandOverPending != 0)
        ServeCarrierGoods();
}

/* 0x43E370 (thiscall, no arguments; ret 0; not virtual). See the header. The stdcall 0x4B17F0 is the rebuilt compare; 0x4B0F70 is the
   original (it has an EH frame, not reproduced here: it is only called). */
void CTradingBuildingRole::RefreshIfUnmatched()
{
    if (secondaryTargetId == 0)
        return;
    const uint32_t first = S4R_CompareObjectsGrid4B17F0(static_cast<uint32_t>(ownerId), secondaryTargetId);
    const uint8_t firstByte = static_cast<uint8_t>(first);
    const uint8_t secondByte = static_cast<uint8_t>(
        S4R_MatchTradeSlots4B0F70(static_cast<uint32_t>(ownerId), secondaryTargetId));
    if (secondByte == 0 || firstByte == 0)
        RefreshTradePiles();
}

/* 0x43B3F0 (thiscall, no arguments; ret 0; not virtual). See the header. The EH frame of the original is not reproduced: it keeps no local
   object, and the callees (the vptr store, free) do not throw. */
CTradingBuildingRole::~CTradingBuildingRole()
{
    if (list2AC != nullptr) {
        /* the trader's destructor (0x4B1180) on the block, then the block is freed */
        reinterpret_cast<game::trade::CInternationalTrader *>(list2AC)->~CInternationalTrader();
        msvc6::OperatorDelete(list2AC);
        list2AC = nullptr;
    }
    msvc6::OperatorDelete(entries2A0);
    entries2A0 = nullptr;
    entries2A4 = nullptr;
    entriesCapacity = nullptr;
    msvc6::OperatorDelete(pileIds);
    pileIds = nullptr;
    pileEnd = nullptr;
    pileCapacity = nullptr;
}

/* the sector object of a sector index: the table of the eco sector objects at 0x7798A4 (one pointer per index) */
static void *SectorObjectAt(uint32_t sector)
{
    return game::ecosector::CEcoSectorManager::SectorSlot(sector);
}

/* 0x43C490 (thiscall, one argument; ret 4; not virtual): the original is a bare `ret 4` (C2 04 00). Nothing runs. */
void CTradingBuildingRole::NoOpStub(uint32_t value)
{
    (void)value;
}

/* 0x43C3E0 (thiscall, three stack arguments; ret 0xC; not virtual). The third argument is not read. */
void CTradingBuildingRole::AddCounterToTable180(uint32_t pileId, uint32_t index, uint32_t unused)
{
    (void)unused;
    if (index == 0)
        return;
    game::simulation::ObjectBase *pile = TradingObjectAt(pileId);
    if (pile == nullptr || TradingKindOf(pile) != 0x10)
        return; /* bug of the original fixed: it read the missing pile */
    auto *role = reinterpret_cast<game::roles::piles::CTradePileRole *>(reinterpret_cast<game::simulation::CPile *>(pile)->role);
    if (role->Counter() == 0)
        return;
    table180[index] = static_cast<uint8_t>(table180[index] + static_cast<uint8_t>(role->Counter()));
    role->SetCounter(0);
}

/* 0x43AFD0 (thiscall, three stack arguments; ret 0xC; not virtual). The third argument is not read. */
void CTradingBuildingRole::PileIndexStep(uint32_t pileId, uint32_t oldGood, uint32_t newGood)
{
    /* the third argument, not the second, picks the table entry and goes to 0x49ADA0 (0x43B016..0x43B030) */
    if (oldGood == 0)
        return;
    game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
    if (owner == nullptr || TradingKindOf(owner) != 8)
        owner = nullptr;
    /* 0x4202D0 (CBuilding::CellRecordHighWord, thiscall on the object; called with null as the original does) */
    const uint32_t sector = static_cast<game::simulation::CBuilding *>(owner)->CellRecordHighWord();
    void *target = SectorObjectAt(sector);
    static_cast<game::ecosector::CEcoSector *>(target)->RemoveTripleV1B8(ownerId, pileId, oldGood);
    if (table180[newGood] != 0)
        static_cast<game::ecosector::CEcoSector *>(target)->AddTripleV1B8(ownerId, pileId, newGood);
}

/* 0x43A8D0 (thiscall, three stack arguments: the pile, cellA, cellB; ret 0xC; not virtual). cellA and cellB index the sector objects
   directly. The pile's slot 15 value (value) and its role's state pick the calls; the loop then runs over the indices 1..42. */
void CTradingBuildingRole::MovePileCells(game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB)
{
    if (cellA == cellB)
        return;
    void *sectorA = SectorObjectAt(cellA);
    void *sectorB = SectorObjectAt(cellB);
    const uint32_t value = pile->GetPileKind();
    auto *pileRole = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);
    const uint16_t pileId = pile->id;
    const uint32_t state = pileRole->State();
    if (state == 0) {
        static_cast<game::ecosector::CEcoSector *>(sectorA)->RemovePairV1A8(ownerId, pileId);
        static_cast<game::ecosector::CEcoSector *>(sectorB)->AddPairV1A8(ownerId, pileId);
    } else if (state == 1 || state == 2) {
        static_cast<game::ecosector::CEcoSector *>(sectorA)->RemoveTripleV1B8(ownerId, pileId, value);
        static_cast<game::ecosector::CEcoSector *>(sectorB)->AddTripleV1B8(ownerId, pileId, value);
    }
    for (uint32_t i = 1; i < 0x2B; ++i) {
        if (table180[i] != 0) {
            S4R_CEcoSector_RemoveOwnerKeyEntry(static_cast<game::ecosector::CEcoSector *>(sectorA), ownerId, i);
            static_cast<game::ecosector::CEcoSector *>(sectorB)->AddOwnerKeyEntry(ownerId, i);
        }
    }
}

/* 0x441AC0 (thiscall, one stack argument, signed; ret 4; not virtual) */
void CTradingBuildingRole::SetPileStatesFive(int32_t count)
{
    if (footprint->tradePileCount <= 0)
        return;
    for (int32_t i = 0; i < footprint->tradePileCount; ++i) {
        if (count > 0) {
            game::simulation::ObjectBase *pile = TradingObjectAt(pileIds[i]);
            if (pile == nullptr || TradingKindOf(pile) != 0x10)
                continue; /* bug of the original fixed: it read the missing pile */
            auto *role = reinterpret_cast<game::roles::piles::CTradePileRole *>(reinterpret_cast<game::simulation::CPile *>(pile)->role);
            if (role->State() == 0) {
                role->SetState(5);
                count -= game::simulation::CPile::kCapacity;
            }
        }
    }
}

/* 0x43CEE0 (thiscall, one stack argument: the index; ret 4; not virtual). See the header. The original's loop reads the pile ids and
   tests every pile's role, as here; the eax of the original at the ret (the footprint) is not reproduced. */
void game::roles::buildings::CTradingBuildingRole::ClearPileCounters(int32_t index)
{
    for (int32_t i = 0; i < footprint->tradePileCount; ++i) {
        game::simulation::ObjectBase *pile = TradingObjectAt(pileIds[i]);
        if (pile == nullptr || TradingKindOf(pile) != 0x10)
            continue; /* bug of the original fixed: it read the missing pile */
        auto *role = reinterpret_cast<game::roles::piles::CTradePileRole *>(reinterpret_cast<game::simulation::CPile *>(pile)->role);
        if (role->Counter() != 0 && table1AB[index] == 0)
            role->SetCounter(0);
    }
}

/* 0x43F720 (one stack argument: the building; ret 4; ecx unused; static). See the header. Bug of the original fixed: a block head
   that is not a ship of kind 2 or 4 was read through a null pointer. */
bool game::roles::buildings::CTradingBuildingRole::BlockShipInState3(game::simulation::CBuilding *building)
{
    const game::movement::TradingBlockRecord *record = TradingBlockRecordOf(building->point50);
    if (record->count == 0)
        return false;
    game::simulation::ObjectBase *ship = TradingShipOfBlockHead(record->headId);
    return ship != nullptr && ship->type == 3;
}

/* 0x43F680 (thiscall, one stack argument: the building; ret 4; bool in al). See the header. Also 0x43F7A0 (not rebuilt; ret 4; ecx
   unused): al = 1 for the types 1, 2 and 3; it is called by its address with this in ecx. */
bool game::roles::buildings::CTradingBuildingRole::BlockShipActive(game::simulation::CBuilding *building)
{
    if (preferredShipId != 0 || shipTargetId != 0)
        return true;
    const game::movement::TradingBlockRecord *record = TradingBlockRecordOf(building->point50);
    if (record->count == 0)
        return false;
    game::simulation::ObjectBase *ship = TradingShipOfBlockHead(record->headId);
    return ship != nullptr && IsActiveShipType(ship->type) != 0;
}

/* 0x43F5E0 (thiscall, one stack argument: the building; ret 4; returns eax). See the header. */
uint32_t game::roles::buildings::CTradingBuildingRole::BlockShipId(game::simulation::CBuilding *building)
{
    const game::movement::TradingBlockRecord *record = TradingBlockRecordOf(building->point50);
    if (record->count != 0) {
        const uint16_t head = record->headId;
        game::simulation::ObjectBase *ship = TradingShipOfBlockHead(head);
        if (ship != nullptr && IsActiveShipType(ship->type) != 0) /* bug of the original fixed: it read a missing head */
            return head;
    }
    return static_cast<uint32_t>(preferredShipId != 0 ? preferredShipId : shipTargetId);
}

/* 0x441A20 (thiscall, three stack arguments; ret 0xC; not virtual). The first argument is not read by the original. */
void CTradingBuildingRole::TakeFromPiles(uint32_t unused, int32_t index, int32_t count)
{
    (void)unused;
    if (footprint->tradePileCount <= 0)
        return;
    for (int32_t i = 0; i < footprint->tradePileCount; ++i) {
        game::simulation::ObjectBase *pile = TradingObjectAt(pileIds[i]);
        if (pile == nullptr || TradingKindOf(pile) != 0x10)
            continue; /* bug of the original fixed: it read the missing pile */
        auto *role = reinterpret_cast<game::roles::piles::CTradePileRole *>(reinterpret_cast<game::simulation::CPile *>(pile)->role);
        if (role->State() != 3 || count <= 0)
            continue;
        /* virtual slot 10 of the pile (the amount byte) */
        if (static_cast<int32_t>(static_cast<game::simulation::CPile *>(pile)->GetAmountByte()) <= 0)
            continue;
        role->SetState(4);
        /* CTradePileRole::TakeAmountFromPile (0x41CD50) returns the amount taken */
        count -= role->TakeAmountFromPile(count, index, pile);
    }
}

/* 0x4418C0 (thiscall, one stack argument: the ship's id; ret 4; not virtual) */
void CTradingBuildingRole::SetShipField278(uint32_t shipId)
{
    shipTargetId = static_cast<int32_t>(shipId);
    hasShipTarget = 1;
    game::simulation::ObjectBase *ship = TradingObjectAt(shipId);
    if (ship != nullptr) {
        const uint8_t kind = TradingKindOf(ship);
        if (kind != 4 && kind != 2)
            ship = nullptr;
    }
    if (game::simulation::GetDwordB8(ship) != 0)
        return;
    auto *transport = static_cast<game::simulation::CTransportShip *>(ship);
    /* GetObjectIdAC (0x4688B0) returns the id that goes to SetIdA8 */
    const uint32_t id = transport->GetObjectIdAC();
    transport->SetIdA8(id);
    transport->SetIdAC(ownerId);
    game::simulation::SetDwordB8(ship, 2u);
    game::tasks::KeyPairAdd(this, ship->id, 1u, transport->signedCountMode);
    /* 0x468E50 (thiscall, one argument: the flag; ret 4) */
    reinterpret_cast<game::simulation::CTransportShip *>(ship)->SetFlagBD(1u);
}

/* 0x43CC40 (thiscall, one stack argument: the new primaryTargetId; ret 4; not virtual). 0x43E4E0 (thiscall, one argument; ret 4) is not rebuilt. */
void CTradingBuildingRole::SetWord17C(uint32_t value)
{
    if (primaryTargetId != 0) {
        game::simulation::ObjectBase *old = TradingObjectAt(primaryTargetId);
        old->CallNotifyObjectReleased(static_cast<int>(ownerId));
    }
    /* the comparison is on the full dword argument, as in the original */
    if (static_cast<uint32_t>(ownerId) == value) {
        primaryTargetId = 0;
        SweepEntriesA();
        /* the original re-reads primaryTargetId after the sweep, which may have changed it */
        NotifyCarriersOfTarget(static_cast<uint32_t>(primaryTargetId));
        return;
    }
    primaryTargetId = static_cast<uint16_t>(value);
    NotifyCarriersOfTarget(static_cast<uint16_t>(value));
    game::simulation::ObjectBase *obj = TradingObjectAt(primaryTargetId);
    static_cast<game::simulation::CBuilding *>(obj)->AppendIdNode(static_cast<int32_t>(ownerId));
    game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
    if (owner != nullptr && TradingKindOf(owner) == 8 &&
        owner->HasFlag(game::simulation::ObjectFlags::Selected))
        DrawIconLinks();
}

/* 0x43D3A0 (thiscall, two stack arguments: the index, the signed delta; ret 8; not virtual). 0x43CEE0 (thiscall, one argument: the index;
   ret 4) is not rebuilt. 0x442160 is SetTable1D6Bits (bounds 0..0x2B; the index 0x2B writes past the 43-byte table, as the
   original does). The owner is read without a null check, as the original reads it. */
void CTradingBuildingRole::AddToTable180(uint32_t index, int32_t delta)
{
    const int32_t i = static_cast<int32_t>(index);
    /* 0x43CEE0 runs with the index unless the owner has flag 0x1000 */
    const auto refreshUnlessOwnerFlag = [this, i]() {
        game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
        if (!owner->HasFlag(game::simulation::ObjectFlags::Working))
            ClearPileCounters(i);
    };
    if (delta == 0) {
        ClearTable1D6Bits(i, 2);
        table180[i] = 0;
        table1AB[i] = 0;
        refreshUnlessOwnerFlag();
        return;
    }
    if (delta == 100) {
        SetTable1D6Bits(i, 2);    /* 0x442160 */
        table180[i] = 100;
        table1AB[i] = 100;
        return;
    }
    if (delta < 0) {
        const int32_t sum = static_cast<int8_t>(table180[i]) + delta;
        if (sum < 0) {
            ClearTable1D6Bits(i, 2);
            table180[i] = 0;
            table1AB[i] = 0;
            refreshUnlessOwnerFlag();
            return;
        }
        table180[i] = static_cast<uint8_t>(sum);
        table1AB[i] = static_cast<uint8_t>(table1AB[i] + delta);
        game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
        if (!owner->HasFlag(game::simulation::ObjectFlags::Working) && table1AB[i] == 0)
            ClearPileCounters(i);
        return;
    }
    SetTable1D6Bits(i, 2);    /* 0x442160 */
    const int32_t sum = static_cast<int8_t>(table180[i]) + delta;
    if (sum > 100) {
        table180[i] = 100;
        table1AB[i] = 100;
        return;
    }
    table180[i] = static_cast<uint8_t>(sum);
    table1AB[i] = static_cast<uint8_t>(table1AB[i] + delta);
}

/* 0x43D540 (thiscall, one stack argument: the index; ret 4; not virtual). 0x4421D0 (one argument; ret 4) is the value with its low two bits
   cleared, sign-extended; 0x4420A0 (thiscall, index and value; ret 8) is the member ApplyIndexKind. The argument slot is written by the original and
   reloaded for the value entryValue, which is the same value the code uses. */
void CTradingBuildingRole::RefreshTable1D6Entry(uint32_t index)
{
    const int32_t i = static_cast<int32_t>(index);
    const int32_t entryValue = static_cast<int32_t>(table1D6[i]) & ~3;
    ClearTable1D6Bits(i, entryValue);
    if (entryValue >= 8) {
        table1D6[i] = 0;
    } else {
        const int32_t mask = (entryValue == 0) ? 4 : 8;
        if (i >= 0 && i <= 0x2B)
            table1D6[i] = static_cast<int8_t>(table1D6[i] | mask);
    }
    game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
    if (owner != nullptr && TradingKindOf(owner) == 8) {
        const int32_t updatedEntryValue = static_cast<int32_t>(table1D6[i]) & ~3;
        S4R_SetSlotPairByTable4B1750(static_cast<uint32_t>(owner->playerAndRace >> 4), reinterpret_cast<uint8_t *>(owner),
                                     static_cast<uint32_t>(i), static_cast<uint32_t>(updatedEntryValue));
    }
    if (entryValue != 0)
        ApplyIndexKind(static_cast<uint32_t>(i), static_cast<uint32_t>(entryValue));
}

/* 0x43F7A0 (one stack argument: the ship type; ret 4; ecx unused; static). al = 1 for the types 1, 2 and 3. */
uint8_t game::roles::buildings::CTradingBuildingRole::IsActiveShipType(uint32_t shipType)
{
    return (shipType == 1u || shipType == 2u || shipType == 3u) ? 1 : 0;
}

/* 0x4420A0 (thiscall, two stack arguments: the index and the kind; ret 8; not virtual). See the header. The loop counter is the eax
   at the ret: it is returned, and it is 0 when the footprint has no piles. The pile role's State is read before the kind test, as the
   original reads it (the role is read for every entry). */
int32_t game::roles::buildings::CTradingBuildingRole::ApplyIndexKind(uint32_t index, uint32_t kind)
{
    int32_t j = 0;
    while (j < static_cast<int32_t>(footprint->tradePileCount)) {
        const uint32_t id = pileIds[j];
        game::simulation::ObjectBase *pile = TradingObjectAt(id);
        if (pile == nullptr || TradingKindOf(pile) != 0x10) {
            ++j;
            continue;
        } /* bug of the original fixed: it read the missing pile */
        auto *role = reinterpret_cast<game::roles::piles::CTradePileRole *>(reinterpret_cast<game::simulation::CPile *>(pile)->role);
        if (kind == 8) {
            if (role->State() == 3) {
                const uint32_t value = static_cast<game::simulation::CPile *>(pile)->GetPileKind();
                if (value == index) {
                    game::tasks::ReleaseTaskLists(pile);
                    role->SetState(2);
                    table22C[value] = 0;
                    table201[value] = 0;
                    role->SetCounter(0);
                }
            }
        } else if (kind == 4) {
            (void)role->State();
        }
        ++j;
    }
    return j;
}

/* 0x441BA0 (thiscall, one stack argument: the building, may be null; ret 4; returns the signed sum in eax). See the header. The
   block of 0x4B0CB0 is freed at the end (0x5AFEF6), as the original does; the EH frame of the original (a cleanup only) is not
   reproduced. */
int32_t game::roles::buildings::CTradingBuildingRole::SumMatchedPileSlot10(game::simulation::ObjectBase *building)
{
    if (building == nullptr)
        return 0;
    if (list2AC == nullptr)
        return 0;

    msvc6::Vector<game::trade::CInternationalTrader::SlotMatch> block = {};
    S4R_CollectByTable4B0CB0(reinterpret_cast<uint8_t *>(&block), reinterpret_cast<uint8_t *>(building));
    game::trade::CInternationalTrader::SlotMatch *const begin = block.first;
    game::trade::CInternationalTrader::SlotMatch *const end = block.last;

    uint32_t acc = 0;
    for (game::trade::CInternationalTrader::SlotMatch *p = begin; p != end; ++p) {
        /* the first dword of the entry is not read by the original */
        const uint32_t key = p->slotIndex;
        /* the building's role is read for each entry; its pileIds are the ones the loop reads (the count is this footprint's) */
        auto *const other = reinterpret_cast<game::roles::buildings::CTradingBuildingRole *>(
            reinterpret_cast<game::simulation::CBuilding *>(building)->role);
        int32_t j = 0;
        while (j < static_cast<int32_t>(footprint->tradePileCount)) {
            const uint32_t id = other->pileIds[j];
            game::simulation::ObjectBase *pile = TradingObjectAt(id);
            if (pile == nullptr || TradingKindOf(pile) != 0x10) {
                ++j; /* bug of the original fixed: it read the missing pile */
                continue;
            }
            const uint32_t value = static_cast<game::simulation::CPile *>(pile)->GetPileKind();
            if (value == key)
                acc += static_cast<game::simulation::CPile *>(pile)->GetAmountByte();
            ++j;
        }
    }
    /* 0x5AFEF6: operator delete (cdecl, one argument: the block's begin; called even when it is null) */
    msvc6::OperatorDelete(begin);
    return static_cast<int32_t>(acc);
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

/* 0x441E90 (thiscall, no arguments; ret 0) */
CC_THISCALL int32_t S4R_CTradingBuildingRole_ShortfallLimit(game::roles::buildings::CTradingBuildingRole *self)
{
    const int32_t r = self->ShortfallLimit();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4421D0 (stdcall, one argument; ret 4) */
CC_STDCALL int32_t S4R_CTradingBuildingRole_ClearLowTwoBits(int8_t value)
{
    const int32_t r = game::roles::buildings::CTradingBuildingRole::ClearLowTwoBits(value);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL int S4R_CTradingBuildingRole_TypeId(game::roles::buildings::CTradingBuildingRole *self)
{
    int r = self->game::roles::buildings::CTradingBuildingRole::TypeId();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CTradingBuildingRole_StepAndDraw(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->game::roles::buildings::CTradingBuildingRole::StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_Slot7(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building)
{
    self->Slot7(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_SwitchProduction(game::roles::buildings::CTradingBuildingRole *self)
{
    self->CTradingBuildingRole::SwitchProduction();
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
    return static_cast<uint32_t>(game::buildings::CBuildingLists::Instance().CountOf(static_cast<int>(player), static_cast<int>(word), static_cast<int>(mode)));
}

/* 0x43D800 (thiscall, two arguments: the object and the flag, of which only the low byte counts; ret 8): virtual slot 22. The
   original's EH frame (fs:[0], the unwind of a local CEvn_Event) is NOT reproduced: its FuncInfo (0x60F440) has no try blocks,
   and the normal path calls no destructor. The struct at 0x794660 is cleared by 0x4A95A0 first (its size is read from its vtable).
   The table values come from 0x4261D0 with the type as the word. For the type 0x20 the hasTarget and, when it is set, the
   footprint's byte 0x1DE are kept; for the type 0x21 the footprint byte is cleared. The pairs at 0x794674 (byte +0 = slot 15,
   byte +1 = slot 10) are the trade piles' values, the pairs untouched for a pile whose slot 10 is zero. The event is 0x25C
   (flag set) or 0x25A, with the lParam 0x794660. */
void game::roles::buildings::CTradingBuildingRole::Slot22(game::simulation::ObjectBase *object, uint8_t flag)
{
    game::info::CPortInfo::Instance().Reset();
    game::roles::buildings::CTradingBuildingRole::StatKind() = 5;
    game::roles::buildings::CTradingBuildingRole::StatRace() = static_cast<uint8_t>(object->Race());

    const uint16_t type = object->type;
    const uint32_t player = static_cast<uint32_t>(object->Player());
    if (type == 0x20 || type == 0x21) {
        game::roles::buildings::CTradingBuildingRole::StatTypeLow() = static_cast<uint8_t>(type);
        game::roles::buildings::CTradingBuildingRole::StatByteB() = 1;
        game::roles::buildings::CTradingBuildingRole::StatByteD() = 0;
        game::roles::buildings::CTradingBuildingRole::StatWorking() = object->HasFlag(game::simulation::ObjectFlags::Working) ? 1 : 0;
        game::roles::buildings::CTradingBuildingRole::StatCount0() = static_cast<uint8_t>(BuildingTableValue(player, type, 0));
        game::roles::buildings::CTradingBuildingRole::StatCount1() = static_cast<uint8_t>(BuildingTableValue(player, type, 1));
    }
    if (type == 0x20) {
        game::roles::buildings::CTradingBuildingRole::StatByteA() = hasTarget;
        if (hasTarget != 0)
            game::roles::buildings::CTradingBuildingRole::StatFootprint() = footprint->inhabitant;
    } else if (type == 0x21) {
        game::roles::buildings::CTradingBuildingRole::StatFootprint() = 0;
    }

    /* the trade piles (the ids at +0x264 to +0x268): slot 10 of a pile is the test; both values are kept in the pairs */
    ::game::info::SlotValuePair *const pairs = TradePairTable();
    for (uint32_t i = 0; pileIds != nullptr && i < TradingListCount(pileIds, pileEnd); ++i) {
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[pileIds[i]];
        game::simulation::CPile *const trade = static_cast<game::simulation::CPile *>(pile);
        if (trade->GetAmountByte() == 0)
            continue;
        pairs[i].slot10 = static_cast<uint8_t>(trade->GetAmountByte());
        pairs[i].slot15 = static_cast<uint8_t>(trade->GetPileKind());
    }

    /* the event: 0x25C with the flag (its low byte), else 0x25A; the lParam is the address 0x794660; wParam 0 */
    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::CEvn_Event event(eventType, 0, reinterpret_cast<uintptr_t>(&::game::info::CPortInfo::Instance()));
    engine::IEventEngine::Current()->SendAMessage(event);
}

namespace {

}

/* 0x441D30 (thiscall, no arguments; ret 0; not virtual). The name is a guess. Nothing runs while secondaryTargetId is zero. Otherwise
   0x43F190, 0x43EE50 and 0x43F000 run on the role, secondaryTargetId is cleared, 0x43CD30 runs on the role, and the owner's cell cleanup runs
   (the tail of slots 8 and 11, CleanUpOwnerNeed). Then for each trade pile id of pileIds (read again at every step) while the
   footprint's count (signed byte +0x39) is above the step: the pile object is kept only when it is of kind 0x10, else it is null,
   and its role (+0x58) is read from it. When 0x41CB60 gives 3, 0x41A790 (the pile's task lists) runs on the pile. Then, when the
   state is 3, 4 or 5 (each test calls 0x41CB60 again, as the original does), the pile's slot 10 gives 1 (above zero) or 0 for
   0x41CAC0 on the role, the pile's slot 15 value is the index for 0x442190 with mask 8 and then mask 4 (table1D6 loses those bits),
   table201 and table22C at the index become 0 and requestCount becomes 0.
   Bug of the original fixed: a pile id that is not a kind 0x10 object gave a null pile whose role was read; it is skipped.
   The eax left at the ret is not reproduced: the callers in the exe (0x43E3C0 and 0x4B0F5B) are not checked for a read of eax. */
void game::roles::buildings::CTradingBuildingRole::RefreshTradePiles()
{
    if (secondaryTargetId == 0)
        return;

    ProbeTradeTargets();
    SweepEntriesA();
    SweepEntriesB();
    secondaryTargetId = 0;
    DrawIconLinks();
    CleanUpOwnerNeed();

    if (static_cast<int8_t>(footprint->tradePileCount) <= 0)
        return;

    int32_t i = 0;
    do {
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(game::simulation::CObjectList::Instance()[pileIds[i]]);
        if (pile == nullptr || static_cast<uint8_t>(pile->kind) != 0x10)
            pile = nullptr;
        if (pile == nullptr)
            continue; /* bug of the original fixed: it read the missing pile */
        game::roles::piles::CTradePileRole *const role = reinterpret_cast<game::roles::piles::CTradePileRole *>(pile->role);

        if (role->State() == 3)
            game::tasks::ReleaseTaskLists(pile);

        if (role->State() == 3 || role->State() == 4 || role->State() == 5) {
            const int32_t slot10 = static_cast<int32_t>(pile->GetAmountByte());
            role->SetState(slot10 > 0 ? 1u : 0u);

            const uint32_t value = pile->GetPileKind();
            ClearTable1D6Bits(static_cast<int32_t>(value), 8);
            ClearTable1D6Bits(static_cast<int32_t>(value), 4);
            table201[value] = 0;
            table22C[value] = 0;
            requestCount = 0;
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

/* Not in the original (see BUGS.md 267). Drops record i itself, as KeyPairRemove does it (the last record is copied over it): that
   function takes the first record with the id, and a reused id can own a valid record of another kind. */
void game::roles::buildings::CTradingBuildingRole::DropEntry(uint32_t i)
{
    --entries2A4;
    entries2A0[i] = *entries2A4;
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
   Fixed here (BUGS.md 267): a kind-1 record whose object is gone is dropped; the original reads the kind byte of a null object.
   Bug of the original kept: a null object or a kind-1 object with a null +0x64 reads address 0x64 (kind 2). */
void game::roles::buildings::CTradingBuildingRole::SweepEntriesA()
{
    uint32_t i = 0;
    for (;;) {
        if (entries2A0 == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(entries2A4 - entries2A0);
        if (i >= static_cast<uint32_t>(count))
            break;

        const uint32_t id = static_cast<uint32_t>(entries2A0[i].id);
        const int32_t kind = entries2A0[i].kind;
        if (kind == 1) {
            /* 0x43EF70 */
            game::simulation::ObjectBase *const obj = TradingObjectAt(id);
            if (obj == nullptr) {
                DropEntry(i);
                continue;
            }
            if (TradingKindOf(obj) == 2) {
                if (game::simulation::GetDwordB8(obj) == 2) {
                    /* 0x4688C0 (ClearSecondaryIdAndDispatch), then 0x4687F0 (RunSecondaryDispatch) on the ship */
                    game::simulation::CTransportShip *const ship = reinterpret_cast<game::simulation::CTransportShip *>(obj);
                    ship->ClearSecondaryIdAndDispatch();
                    ship->RunSecondaryDispatch();
                    game::tasks::KeyPairRemove(this, id, 1u);
                    --i;
                }
                if (ShipByteBD(obj) != 0) {
                    game::tasks::KeyPairRemove(this, id, 1u);
                    --i;
                }
            }
        } else if (kind == 2) {
            /* 0x43EF03 */
            game::simulation::ObjectBase *obj = TradingObjectAt(id);
            if (obj == nullptr || TradingKindOf(obj) != 1)
                obj = nullptr;
            game::roles::settlers::CDonkeyRole *const owner = DonkeyTaskOf(obj);
            if (game::tasks::GetDwordAt40(owner) == 2) {
                owner->ReleaseTarget38();
                owner->ReleaseTarget34();
                game::tasks::KeyPairRemove(this, id, 2u);
                --i;
            }
            if (owner->entries[1].byte08 != 0) {
                game::tasks::KeyPairRemove(this, id, 2u);
                game::tasks::SetOwnerValue(owner, 1u);
                owner->SwapTargets();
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
   Kind 1: the object of the id is kept when its kind is 2 or 4 (else null, the original's select). GetDwordB8 of it (0x468BD0) equal
   to 1 runs RunSecondaryDispatch (0x4687F0) and removes the record with kind 1. Fixed here (BUGS.md 267): when the select gives null
   the record is dropped; the original calls the getter with it and crashes at 0x468BD0.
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

        const uint32_t id = static_cast<uint32_t>(entries2A0[i].id);
        const int32_t kind = entries2A0[i].kind;
        if (kind == 1) {
            /* 0x43F117 */
            game::simulation::ObjectBase *obj = TradingObjectAt(id);
            if (obj != nullptr) {
                const uint8_t objKind = TradingKindOf(obj);
                if (objKind != 4 && objKind != 2)
                    obj = nullptr;
            }
            if (obj == nullptr) {
                DropEntry(i);
                continue;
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
            if (obj == nullptr) {
                game::tasks::KeyPairRemove(this, id, 2u); /* bug of the original fixed: it read the missing donkey */
                --i;
            } else {
                game::roles::settlers::CDonkeyRole *const owner = DonkeyTaskOf(obj);
                if (game::tasks::GetDwordAt40(owner) == 1) {
                    owner->ReleaseTarget34();
                    game::tasks::KeyPairRemove(this, id, 2u);
                    --i;
                }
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

/* 0x43F190 (thiscall, no arguments; ret 0; not virtual). The name is a guess. blocked is true when the object of primaryTargetId has the flags
   0x3000000 (a missing object is not blocked; bug of the original fixed, it read it unchecked, as it did for a missing carrier below). Then, in this order, only the first one set acts:
   hasShipTarget: blocked runs 0x43FBB0 on the role; else 0x468AC0 gets the object of shipTargetId when it is of kind 2 or 4 (else null).
   hasCartTarget: blocked runs 0x440DF0 on the role; else CCart::RefreshSectorLink (0x460B60) gets the object of cartTargetId when it is of kind 2
   or 4 (else null).
   hasDonkeyTarget: blocked runs 0x4405A0 on the role; else CDonkeyRole::TaskEndCheck (0x449370) runs on the dword +0x64 of the object of
   donkeyTargetId when that object is of kind 1 (else null: the read of address 0x64, a crash, as in the original). Its bool is not kept.
   The eax left at the ret is not reproduced: the callers (0x4415B8, 0x441D44) do not read it. */
void game::roles::buildings::CTradingBuildingRole::ProbeTradeTargets()
{
    bool blocked = false;
    if (primaryTargetId != 0) {
        const game::simulation::ObjectBase *const target = TradingObjectAt(primaryTargetId);
        if (target != nullptr &&
            target->HasFlag(game::simulation::ObjectFlags::UnderConstruction | game::simulation::ObjectFlags::Bit25))
            blocked = true;
    }

    if (hasShipTarget != 0) {
        if (blocked) {
            ClearShipTarget();
            return;
        }
        game::simulation::ObjectBase *arg = TradingObjectAt(static_cast<uint32_t>(shipTargetId));
        if (arg != nullptr && TradingKindOf(arg) != 4 && TradingKindOf(arg) != 2)
            arg = nullptr;
        /* the ship's reset (0x468AC0, CTransportShip::ResetSecondaryDispatch) */
        if (arg != nullptr)
            reinterpret_cast<game::simulation::CTransportShip *>(arg)->ResetSecondaryDispatch();
        return;
    }

    if (hasCartTarget != 0) {
        if (blocked) {
            RouteCartGoods();
            return;
        }
        game::simulation::ObjectBase *arg = TradingObjectAt(static_cast<uint32_t>(cartTargetId));
        if (arg != nullptr && TradingKindOf(arg) != 4 && TradingKindOf(arg) != 2)
            arg = nullptr;
        /* 0x460B60 is CCart::RefreshSectorLink (rebuilt) */
        if (arg != nullptr)
            reinterpret_cast<game::simulation::CCart *>(arg)->RefreshSectorLink();
        return;
    }

    if (hasDonkeyTarget != 0) {
        if (blocked) {
            ClearDonkeyTarget();
            return;
        }
        game::simulation::ObjectBase *obj = TradingObjectAt(static_cast<uint32_t>(donkeyTargetId));
        if (obj == nullptr || TradingKindOf(obj) != 1)
            return;
        /* 0x449370 is CDonkeyRole::TaskEndCheck (rebuilt) */
        DonkeyTaskOf(obj)->TaskEndCheck();
    }
}

/* 0x43CD30 (thiscall, no arguments; ret 0; not virtual). The name is a guess. DrawIconLinkTo runs for primaryTargetId when it is nonzero, then for
   secondaryTargetId when it is nonzero. The eax left at the ret is not reproduced: the callers that return it (0x43CCCB, 0x441A17) are not
   part of this port, and the value depends on the last word read, so it is not defined by the listing. */
void game::roles::buildings::CTradingBuildingRole::DrawIconLinks()
{
    if (primaryTargetId != 0)
        DrawIconLinkTo(primaryTargetId);
    if (secondaryTargetId != 0)
        DrawIconLinkTo(secondaryTargetId);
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
    const int32_t ownerPoint = bothBuildings ? static_cast<game::simulation::CBuilding *>(owner)->point50
                                             : static_cast<game::simulation::CBuilding *>(owner)->point4C;
    const int32_t targetPoint = bothBuildings ? static_cast<game::simulation::CBuilding *>(target)->point50
                                              : static_cast<game::simulation::CBuilding *>(target)->point4C;
    const uint32_t mode = bothBuildings ? 0x100u : 0u;

    game::roles::buildings::CTradingBuildingRole::IconLinkX() = static_cast<uint32_t>(ownerPoint) & 0xFFFFu;
    game::roles::buildings::CTradingBuildingRole::IconLinkY() = ownerPoint >> 16;
    const int32_t ownerPos = static_cast<int>(owner->pos);
    /* 0x4029C0 (cdecl, four arguments: x, y, the low and the high word of the position; ret 0) */
    S4R_DrawIconLine_4029C0(static_cast<int32_t>(static_cast<uint32_t>(ownerPoint) & 0xFFFFu), ownerPoint >> 16,
                            static_cast<int32_t>(static_cast<uint32_t>(ownerPos) & 0xFFFFu), ownerPos >> 16);

    /* 0x519F80 is game::astar::EnumeratePath (rebuilt; cdecl, four arguments: start, goal, the callback 0x43DA20, the mode) */
    game::astar::EnumeratePath(game::map::MapPosition(ownerPoint), game::map::MapPosition(targetPoint),
                               reinterpret_cast<void *>(&S4R_DrawPathCellLine_43DA20), mode);

    const int32_t targetPos = static_cast<int>(target->pos);
    S4R_DrawIconLine_4029C0(static_cast<int32_t>(game::roles::buildings::CTradingBuildingRole::IconLinkX()), game::roles::buildings::CTradingBuildingRole::IconLinkY(),
                            static_cast<int32_t>(static_cast<uint32_t>(targetPos) & 0xFFFFu), targetPos >> 16);

    engine::IGfxEngine::Current()->EnableIconLayer(true);
}

/* 0x43FBB0 (thiscall, no arguments; ret 0; not virtual). The name is a guess. The ship of shipTargetId is kept only when it is of kind 2 or
   4; its byte +0xBD (read before and after the 0x43CD10 call, as the original does) is the flag of 0x43CD10, which picks primaryTargetId or
   secondaryTargetId. The object of that word must be of kind 8, else nothing runs. Then KeyPairAdd(building role, shipTargetId, 1, byte +0xBD),
   SetDwordB8(ship, 1), and the ship gets the owner's id (the owner is kept only when of kind 8, else null) through 0x468A90, then
   0x4689F0 runs on the ship. Field278 and hasShipTarget are cleared. Bug of the original kept: a null ship reads address 0xBD.
   The eax left at the ret is not reproduced: it depends on 0x4689F0; the callers (ProbeTradeTargets and the dispatcher 0x43ECF0)
   do not read it. */
void game::roles::buildings::CTradingBuildingRole::ClearShipTarget()
{
    if (shipTargetId == 0)
        return;

    game::simulation::ObjectBase *ship = TradingObjectAt(static_cast<uint32_t>(shipTargetId));
    if (ship == nullptr || (TradingKindOf(ship) != 2 && TradingKindOf(ship) != 4))
        ship = nullptr;

    const uint8_t flagBD = ShipByteBD(ship);
    const uint32_t word = PickTargetWord(flagBD);
    game::simulation::ObjectBase *building = TradingObjectAt(word);
    if (building == nullptr || TradingKindOf(building) != 8)
        return;

    game::tasks::KeyPairAdd(static_cast<game::simulation::CBuilding *>(building)->role, static_cast<uint32_t>(shipTargetId), 1u,
                            ShipByteBD(ship));
    game::simulation::SetDwordB8(ship, 1u);

    game::simulation::ObjectBase *owner = TradingObjectAt(ownerId);
    if (owner == nullptr || TradingKindOf(owner) != 8)
        owner = nullptr;
    const uint32_t ownerIdWord = owner->id;

    static_cast<game::simulation::CTransportShip *>(ship)->SetPointB0FromObject(ownerIdWord);
    static_cast<game::simulation::CTransportShip *>(ship)->PostPositionOfIdA8();

    shipTargetId = 0;
    hasShipTarget = 0;
}

/* 0x440DF0 (thiscall, no arguments; ret 0; not virtual). The name is a guess. The cart of cartTargetId is kept only when it is of kind 2 or 4
   (else null). The building is the object of primaryTargetId when it is of kind 8 (else null); its point (+0x4C) is read before the cart's
   position (+0x18), as the original does. FindPath (flags 2) writes into a 0x58-byte result: the original's frame ends there, so the
   result is that size. When a path is found: the cart's byte +0x13D is read, KeyPairAdd(building role, cartTargetId, 3, byte), then
   SetPending138(1), ApplyObjectA and RegisterForLogicUpdate(1) run on the cart. Otherwise, for each kind 0 to 0x2A: the count of the
   kind (CountGoods); when it is not zero and KindShortfall (0x43C510) answers 0, the count goes in
   chunks of up to eight (a signed compare: the chunk is the count when it is at most eight) to the pile manager at the building's
   point (the point is read again for each chunk; x is the low word, y the high word, signed), and each chunk is removed from the cart
   (RemoveGoods); then the cart's RefreshSectorLink runs. Both paths end with cartTargetId and hasCartTarget cleared.
   The eax left at the ret is not reproduced: it depends on the last callee of each path; the callers (the dispatcher 0x43ECF0 and
   ProbeTradeTargets) do not read it. */
void game::roles::buildings::CTradingBuildingRole::RouteCartGoods()
{
    if (cartTargetId == 0)
        return;

    game::simulation::ObjectBase *carrier = TradingObjectAt(static_cast<uint32_t>(cartTargetId));
    if (carrier == nullptr || (TradingKindOf(carrier) != 2 && TradingKindOf(carrier) != 4))
        carrier = nullptr;

    game::simulation::ObjectBase *building = TradingObjectAt(static_cast<uint32_t>(primaryTargetId));
    if (building == nullptr || TradingKindOf(building) != 8)
        building = nullptr;

    const int32_t goal = static_cast<game::simulation::CBuilding *>(building)->point4C;
    const game::map::MapPosition start = carrier->pos;
    uint8_t result[0x58];
    if (game::astar::AStarTiling::FindPath(start, game::map::MapPosition(goal), result, 2u) != 0) {
        game::simulation::CCart *const cart = reinterpret_cast<game::simulation::CCart *>(carrier);
        game::tasks::KeyPairAdd(static_cast<game::simulation::CBuilding *>(building)->role, static_cast<uint32_t>(cartTargetId), 3u,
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
                const int32_t chunk = goods <= game::simulation::CPile::kCapacity ? goods : game::simulation::CPile::kCapacity;
                const uint32_t point = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(building)->point4C);
                game::simulation::CPileManager::Instance()->DepositNear(static_cast<int32_t>(point & 0xFFFFu),
                                                                        static_cast<int32_t>(point) >> 16, kind, chunk);
                cart->RemoveGoods(kind, chunk);
                goods -= chunk;
            } while (goods != 0);
        }
        cart->RefreshSectorLink();
    }

    cartTargetId = 0;
    hasCartTarget = 0;
}

/* 0x4405A0 (thiscall, no arguments; ret 0; not virtual). The name is a guess. The object of donkeyTargetId is kept only when of kind 1 (else
   null); its task (+0x64) is the receiver of the calls. The task's byte +0x68 is read once and picks the word of 0x43CD10; SetPtrAt34
   gets that word, the task's +0x38 gets the owner's id (0x448EA0, not rebuilt), SetOwnerValue(task, 1) runs, then 0x448640 (not
   rebuilt) runs on the task. Field284 and hasDonkeyTarget are cleared. The eax left at the ret is not reproduced: it is the value of 0x448640;
   the callers (the dispatcher 0x43ECF0 and ProbeTradeTargets) do not read it. */
void game::roles::buildings::CTradingBuildingRole::ClearDonkeyTarget()
{
    if (donkeyTargetId == 0)
        return;

    game::simulation::ObjectBase *obj = TradingObjectAt(static_cast<uint32_t>(donkeyTargetId));
    if (obj == nullptr || TradingKindOf(obj) != 1)
        obj = nullptr;
    game::roles::settlers::CDonkeyRole *const task = DonkeyTaskOf(obj);

    const uint8_t flag68 = task->entries[1].byte08;
    const uint32_t word = PickTargetWord(flag68);
    game::tasks::SetPtrAt34(task, word);

    /* 0x448EA0 (thiscall, one argument: the owner's id; ret 4; not rebuilt): the task's +0x38 */
    task->SetField38(ownerId);
    game::tasks::SetOwnerValue(task, 1u);
    /* 0x448640 (thiscall, no arguments; ret 0; not rebuilt) */
    task->WakeTarget();

    donkeyTargetId = 0;
    hasDonkeyTarget = 0;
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
void game::roles::buildings::CTradingBuildingRole::Dump(io::stream::TextWriter &os)
{
    game::roles::IBuildingRole::Dump(os);
    os << ' '; os << 4u; os << ' ';
    os << ' '; os << primaryTargetId; os << ' ';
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
        os << ' '; os.PutBoolByte(run257[k]); os << ' ';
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
    os << ' '; os << static_cast<int>(shipTargetId); os << ' ';
    os << ' '; os.PutBoolByte(hasShipTarget); os << ' ';
    os << ' '; os.PutBoolByte(shipSweepPending); os << ' ';
    os << ' '; os << static_cast<int>(preferredShipId); os << ' ';
    os << ' '; os << static_cast<int>(donkeyTargetId); os << ' ';
    os << ' '; os.PutBoolByte(hasDonkeyTarget); os << ' ';
    os << ' '; os.PutBoolByte(donkeySweepPending); os << ' ';
    os << ' '; os << static_cast<int>(secondDonkeyTargetId); os << ' ';
    os << ' '; os << static_cast<int>(cartTargetId); os << ' ';
    os << ' '; os.PutBoolByte(hasCartTarget); os << ' ';
    os << ' '; os.PutBoolByte(carrierHandOverPending); os << ' ';
    os << ' '; os << static_cast<int>(carrierId); os << ' ';
    /* the 12-byte entries: the count is the signed difference divided by 12, 0 for a null begin */
    uint32_t entryCount = 0;
    if (entries2A0 != nullptr)
        entryCount = static_cast<uint32_t>(static_cast<int32_t>(reinterpret_cast<uintptr_t>(entries2A4) - reinterpret_cast<uintptr_t>(entries2A0)) / 12);
    os << ' '; os << static_cast<unsigned>(entryCount); os << ' ';
    for (uint32_t i = 0; i < entryCount; ++i) {
        os << ' '; os << static_cast<int>(entries2A0[i].id); os << ' ';
        os << ' '; os << static_cast<int>(entries2A0[i].kind); os << ' ';
        os << ' '; os.PutBoolByte(entries2A0[i].flag8); os << ' ';
    }
    os << ' '; os << secondaryTargetId; os << ' ';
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
    os << ' '; os << static_cast<int>(requestCount); os << ' ';
}

void CC_THISCALL S4R_CTradingBuildingRole_Dump(game::roles::buildings::CTradingBuildingRole *self, void *stream)
{
    self->game::roles::buildings::CTradingBuildingRole::Dump(*(io::stream::TextWriter *)stream);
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

CC_THISCALL int32_t S4R_CTradingBuildingRole_SumAmountsForIndex(game::roles::buildings::CTradingBuildingRole *self, int32_t index)
{
    const int32_t r = self->SumAmountsForIndex(index);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* the static member has no ecx: the first thiscall argument is the unused ecx of the original */
CC_THISCALL int32_t S4R_CTradingBuildingRole_TargetKindShortfall(void *unusedEcx, uint32_t word, int32_t index)
{
    const int32_t r = game::roles::buildings::CTradingBuildingRole::TargetKindShortfall(word, index);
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
    self->game::roles::buildings::CTradingBuildingRole::~CTradingBuildingRole();
    S4R_NO_TAIL_JUMP();
}

/* 0x4419C0 (thiscall, one argument: the id; ret 4) */
CC_THISCALL void S4R_CTradingBuildingRole_ClearWord17EIfEquals(game::roles::buildings::CTradingBuildingRole *self, uint32_t id)
{
    self->ClearWord17EIfEquals(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x4419E0 (thiscall, one argument: the id; ret 4) */
CC_THISCALL void S4R_CTradingBuildingRole_SetWord17EIfZero(game::roles::buildings::CTradingBuildingRole *self, uint32_t id)
{
    self->SetWord17EIfZero(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x441EA0 (thiscall, one argument: the index; ret 4) */
CC_THISCALL void S4R_CTradingBuildingRole_UpdateShortfallForIndex(game::roles::buildings::CTradingBuildingRole *self, uint32_t index)
{
    self->UpdateShortfallForIndex(index);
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

/* 0x442160 (thiscall, two arguments: the index, the mask; ret 8) */
CC_THISCALL int32_t S4R_CTradingBuildingRole_SetTable1D6Bits(game::roles::buildings::CTradingBuildingRole *self, int32_t index, int32_t mask)
{
    const int32_t r = self->SetTable1D6Bits(index, mask);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4413A0 (thiscall, one argument: the index; ret 4) */
CC_THISCALL int32_t S4R_CTradingBuildingRole_CountBusyPilesForIndex(game::roles::buildings::CTradingBuildingRole *self, int32_t index)
{
    const int32_t r = self->CountBusyPilesForIndex(index);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x43DA60 (thiscall, two arguments: the building, the index; ret 8; answers al) */
CC_THISCALL uint8_t S4R_CTradingBuildingRole_AssignPilesForTable180(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, int32_t index)
{
    const uint8_t r = self->AssignPilesForTable180(building, index) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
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

/* 0x441F00 (thiscall, two stack arguments: the building, the index; ret 8; answers al) */
CC_THISCALL uint8_t S4R_CTradingBuildingRole_AssignIdlePilesForIndex(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, int32_t index)
{
    const uint8_t r = self->AssignIdlePilesForIndex(building, index) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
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

/* 0x43F450 (thiscall, three stack arguments; ret 0xC; answers al) */
CC_THISCALL uint8_t S4R_CTradingBuildingRole_AssignShipToTrade(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, game::simulation::ObjectBase *target, uint32_t flag)
{
    const uint8_t r = self->AssignShipToTrade(building, target, flag);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL uint8_t S4R_CTradingBuildingRole_AssignDonkeyToTrade(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building, game::simulation::ObjectBase *target, uint32_t flag)
{
    const uint8_t r = self->AssignDonkeyToTrade(building, target, flag);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CTradingBuildingRole_NotifyCarriersOfTarget(game::roles::buildings::CTradingBuildingRole *self, uint32_t targetId)
{
    self->NotifyCarriersOfTarget(targetId);
    S4R_NO_TAIL_JUMP();
}

/* 0x43FC80 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_SweepShipTarget(game::roles::buildings::CTradingBuildingRole *self)
{
    self->SweepShipTarget();
    S4R_NO_TAIL_JUMP();
}

/* 0x43F860 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_ServeShipPiles(game::roles::buildings::CTradingBuildingRole *self)
{
    self->ServeShipPiles();
    S4R_NO_TAIL_JUMP();
}

/* 0x440280 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_ServeDonkeyPiles(game::roles::buildings::CTradingBuildingRole *self)
{
    self->ServeDonkeyPiles();
    S4R_NO_TAIL_JUMP();
}

/* 0x440C60 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_ServeCartPiles(game::roles::buildings::CTradingBuildingRole *self)
{
    self->ServeCartPiles();
    S4R_NO_TAIL_JUMP();
}

/* 0x440620 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_SweepDonkeyTarget(game::roles::buildings::CTradingBuildingRole *self)
{
    self->SweepDonkeyTarget();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_NoOpStub(game::roles::buildings::CTradingBuildingRole *self, uint32_t value)
{
    self->NoOpStub(value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_AddCounterToTable180(game::roles::buildings::CTradingBuildingRole *self, uint32_t pileId, uint32_t index, uint32_t unused)
{
    self->AddCounterToTable180(pileId, index, unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_PileIndexStep(game::roles::buildings::CTradingBuildingRole *self, uint32_t pileId, uint32_t oldGood, uint32_t newGood)
{
    self->PileIndexStep(pileId, oldGood, newGood);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_MovePileCells(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CPile *pile, uint32_t cellA, uint32_t cellB)
{
    self->MovePileCells(pile, cellA, cellB);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_SetPileStatesFive(game::roles::buildings::CTradingBuildingRole *self, int32_t count)
{
    self->SetPileStatesFive(count);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_TakeFromPiles(game::roles::buildings::CTradingBuildingRole *self, uint32_t unused, int32_t index, int32_t count)
{
    self->TakeFromPiles(unused, index, count);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CTradingBuildingRole_SetShipField278(game::roles::buildings::CTradingBuildingRole *self, uint32_t shipId)
{
    self->SetShipField278(shipId);
    S4R_NO_TAIL_JUMP();
}

/* 0x43CC40 (thiscall, one stack argument; ret 4) */
CC_THISCALL void S4R_CTradingBuildingRole_SetWord17C(game::roles::buildings::CTradingBuildingRole *self, uint32_t value)
{
    self->SetWord17C(value);
    S4R_NO_TAIL_JUMP();
}

/* 0x43D3A0 (thiscall, two stack arguments; ret 8) */
CC_THISCALL void S4R_CTradingBuildingRole_AddToTable180(game::roles::buildings::CTradingBuildingRole *self, uint32_t index, int32_t delta)
{
    self->AddToTable180(index, delta);
    S4R_NO_TAIL_JUMP();
}

/* 0x43D540 (thiscall, one stack argument; ret 4) */
CC_THISCALL void S4R_CTradingBuildingRole_RefreshTable1D6Entry(game::roles::buildings::CTradingBuildingRole *self, uint32_t index)
{
    self->RefreshTable1D6Entry(index);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CTradingBuildingRole_IsActiveShipType(void *unusedEcx, uint32_t shipType)
{
    (void)unusedEcx;
    const uint8_t result = game::roles::buildings::CTradingBuildingRole::IsActiveShipType(shipType);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL int32_t S4R_CTradingBuildingRole_ApplyIndexKind(game::roles::buildings::CTradingBuildingRole *self, uint32_t index, uint32_t kind)
{
    const int32_t result = self->ApplyIndexKind(index, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int32_t S4R_CTradingBuildingRole_SumMatchedPileSlot10(game::roles::buildings::CTradingBuildingRole *self, game::simulation::ObjectBase *building)
{
    const int32_t result = self->SumMatchedPileSlot10(building);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x43E030 (thiscall, one stack argument; ret 4) */
CC_THISCALL int32_t S4R_CTradingBuildingRole_SumAmountsForIndexState4(game::roles::buildings::CTradingBuildingRole *self, int32_t index)
{
    const int32_t result = self->SumAmountsForIndexState4(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x441150 (thiscall, three stack arguments; ret 0xC) */
CC_THISCALL int32_t S4R_CTradingBuildingRole_PlaceKeyOnPiles(game::roles::buildings::CTradingBuildingRole *self, int32_t key, int32_t count, uint32_t flag)
{
    const int32_t left = self->PlaceKeyOnPiles(key, count, flag);
    S4R_NO_TAIL_JUMP();
    return left;
}

/* 0x440F30 (thiscall, no stack arguments; ret 0) */
CC_THISCALL void S4R_CTradingBuildingRole_ServeCarrierGoods(game::roles::buildings::CTradingBuildingRole *self)
{
    self->ServeCarrierGoods();
    S4R_NO_TAIL_JUMP();
}

/* 0x4417C0 (thiscall, one stack argument; ret 4) */
CC_THISCALL void S4R_CTradingBuildingRole_SetDonkeyTarget(game::roles::buildings::CTradingBuildingRole *self, uint32_t id)
{
    self->SetDonkeyTarget(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x43F440 (thiscall, no stack arguments; ret 0; answers al) */
CC_THISCALL uint8_t S4R_CTradingBuildingRole_HasShipAssigned(game::roles::buildings::CTradingBuildingRole *self)
{
    const bool result = self->HasShipAssigned();
    S4R_NO_TAIL_JUMP();
    return result ? 1 : 0;
}

/* 0x43CEE0 (thiscall, ret 4) */
CC_THISCALL void S4R_CTradingBuildingRole_ClearPileCounters(game::roles::buildings::CTradingBuildingRole *self, int32_t index)
{
    self->ClearPileCounters(index);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

/* 0x43F720 (static; ret 4; ecx unused) */
CC_THISCALL uint8_t S4R_CTradingBuildingRole_BlockShipInState3(void *unusedEcx, game::simulation::CBuilding *building)
{
    (void)unusedEcx;
    const bool result = game::roles::buildings::CTradingBuildingRole::BlockShipInState3(building);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result ? 1 : 0;
}

/* 0x440140 (static; ret 4; ecx unused) */
CC_THISCALL uint8_t S4R_CTradingBuildingRole_CellHoldsDonkey(void *unusedEcx, game::simulation::CBuilding *building)
{
    (void)unusedEcx;
    const bool result = game::roles::buildings::CTradingBuildingRole::CellHoldsDonkey(building);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result ? 1 : 0;
}

/* 0x43F680 (thiscall, ret 4) */
CC_THISCALL uint8_t S4R_CTradingBuildingRole_BlockShipActive(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building)
{
    const bool result = self->BlockShipActive(building);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result ? 1 : 0;
}

/* 0x43F5E0 (thiscall, ret 4) */
CC_THISCALL uint32_t S4R_CTradingBuildingRole_BlockShipId(game::roles::buildings::CTradingBuildingRole *self, game::simulation::CBuilding *building)
{
    const uint32_t result = self->BlockShipId(building);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* 0x43B4A0 (thiscall, one argument: the stream; ret 4; returns this): see CTradingBuildingRole.hpp. */
game::roles::buildings::CTradingBuildingRole *game::roles::buildings::CTradingBuildingRole::ConstructForLoad(io::stream::TextReader &stream)
{
    IBuildingRole::LoadFromStream(stream); /* 0x428D70 */

    /* the allocator byte of each vector comes from the argument slot, which still holds the stream */
    const uint8_t allocByte = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(&stream));
    util::SUShortVector &piles = *reinterpret_cast<util::SUShortVector *>(&pileIdsAlloc);
    piles.Construct(&allocByte);
    entriesAlloc = allocByte;
    entries2A0 = nullptr;
    entries2A4 = nullptr;
    entriesCapacity = nullptr;

    /* the original's unwind actions from here: the entry vector (0x4421E0), the pile ids (0x41E3C0), the base (0x41D840) */
    msvc6::UnwindGuard onThrow([&] {
        msvc6::OperatorDelete(entries2A0);
        entries2A0 = nullptr;
        entries2A4 = nullptr;
        entriesCapacity = nullptr;
        msvc6::OperatorDelete(pileIds);
        pileIds = nullptr;
        pileEnd = nullptr;
        pileCapacity = nullptr;
    });

    void *const block = msvc6::OperatorNew(sizeof(game::trade::CInternationalTrader));
    {
        msvc6::UnwindGuard onTraderThrow([block] { msvc6::OperatorDelete(block); });
        list2AC = block != nullptr
                      ? ::new (block) game::trade::CInternationalTrader() /* 0x4B1340 */
                      : nullptr;
        onTraderThrow.Dismiss();
    }
    requestCount = 0;

    unsigned version = 0;
    stream >> (&version);
    for (int i = 0; i < 0x2B; ++i) {
        table1AB[i] = 0;
        table201[i] = 0;
        table22C[i] = 0;
    }
    if (version < 1)
        game::persistence::ThrowInvalidEntityVersion();

    /* the temporary of every 16-bit read is the argument slot, which now holds the trader's block */
    uint16_t word = static_cast<uint16_t>(reinterpret_cast<uintptr_t>(list2AC));
    unsigned elementSize = 0; /* saved before each list; not used */
    unsigned count = 0;
    const auto readByte = [&]() -> uint8_t {
        stream >> (reinterpret_cast<short *>(&word));
        return static_cast<uint8_t>(word);
    };
    const auto readBool = [&](uint8_t &field) { stream >> (reinterpret_cast<bool *>(&field)); };
    const auto readInt = [&](int32_t &field) { stream >> (&field); };
    /* a saved table: the element size, the count, then one value per element. A longer table is read into a temporary
       block and cut to the 43 entries. */
    const auto readTable = [&](uint8_t *table) {
        elementSize = 0;
        count = 0;
        stream >> (&elementSize);
        stream >> (&count);
        if (count > 0x2B) {
            uint8_t *const saved = static_cast<uint8_t *>(msvc6::OperatorNew(count));
            for (unsigned i = 0; i < count; ++i)
                saved[i] = readByte();
            for (int i = 0; i < 0x2B; ++i)
                table[i] = saved[i];
            msvc6::OperatorDelete(saved);
        } else {
            for (unsigned i = 0; i < count; ++i)
                table[i] = readByte();
        }
    };

    if (version <= 4) {
        stream >> (&primaryTargetId);
        readTable(table180);
        readTable(table1AB);
        for (int i = 0; i < 8; ++i) /* eight of the nine bytes of run257 */
            readBool(run257[i]);
        readTable(reinterpret_cast<uint8_t *>(table1D6));

        count = 0;
        stream >> (&count);
        for (unsigned i = 0; i < count; ++i) {
            stream >> (&word);
            S4R_SUShortVector_Insert(&piles, pileEnd, &word); /* 0x442240 */
        }

        readInt(field274);
        readInt(shipTargetId);
        readBool(hasShipTarget);
        readBool(shipSweepPending);
        readInt(preferredShipId);
        readInt(donkeyTargetId);
        readBool(hasDonkeyTarget);
        readBool(donkeySweepPending);
        readInt(secondDonkeyTargetId);
        readInt(cartTargetId);
        readBool(hasCartTarget);
        readBool(carrierHandOverPending);
        readInt(carrierId);

        /* the entries. Up to version 2 they are two ints (the flag is cleared); later the flag is saved too. */
        stream >> (&count);
        Entry2A0 oldEntry{};
        Entry2A0 entry{};
        int32_t first = static_cast<int32_t>(elementSize);
        int32_t second = 0;
        for (unsigned i = 0; i < count; ++i) {
            const Entry2A0 *value;
            if (version <= 2) {
                readInt(first);
                readInt(second);
                oldEntry.id = first;
                oldEntry.kind = second;
                oldEntry.flag8 = 0;
                value = &oldEntry;
            } else {
                readInt(entry.id);
                readInt(entry.kind);
                readBool(entry.flag8);
                value = &entry;
            }
            /* the entry vector is a VC6 vector (its insert is 0x4423F0 in the exe) */
            reinterpret_cast<msvc6::Vector<Entry2A0> *>(&entriesAlloc)->PushBack(*value);
        }
    }

    if (version == 1) {
        secondaryTargetId = 0;
    } else {
        stream >> (&secondaryTargetId);
        if (version >= 3) {
            readTable(table201);
            readTable(table22C);
        }
        if (version >= 4)
            readInt(requestCount);
    }
    onThrow.Dismiss();
    return this;
}

/* 0x43B240 (thiscall, no arguments; ret 0; returns this): see CTradingBuildingRole.hpp */
game::roles::buildings::CTradingBuildingRole::CTradingBuildingRole(Created created)
    : IBuildingRole(created)
{
    /* the allocator bytes of the two vectors: the original stores an uninitialised stack byte (MSVC6's empty allocator), so 0 */
    pileIdsAlloc = 0;
    pileIds = nullptr;
    pileEnd = nullptr;
    pileCapacity = nullptr;
    entriesAlloc = 0;
    entries2A0 = nullptr;
    entries2A4 = nullptr;
    entriesCapacity = nullptr;
    primaryTargetId = 0;
    secondaryTargetId = 0;
    iconLayerFlag = 0;
    field274 = 0;
    shipTargetId = 0;
    hasShipTarget = 0;
    shipSweepPending = 0;
    preferredShipId = 0;
    donkeyTargetId = 0;
    hasDonkeyTarget = 0;
    donkeySweepPending = 0;
    secondDonkeyTargetId = 0;
    cartTargetId = 0;
    hasCartTarget = 0;
    carrierHandOverPending = 0;
    carrierId = 0;

    /* the trader: the original allocates 12 bytes (push 0xC); its construction 0x4B1340 may throw, and then the block is freed */
    void *const block = msvc6::OperatorNew(0x0C);
    {
        msvc6::UnwindGuard onTraderThrow([block] { msvc6::OperatorDelete(block); });
        list2AC = block != nullptr
                      ? ::new (block) game::trade::CInternationalTrader() /* 0x4B1340 */
                      : nullptr;
        onTraderThrow.Dismiss();
    }
    requestCount = 0;
}

/* 0x43B240 (thiscall, no arguments; ret 0; returns this): thunk to CTradingBuildingRole::Construct */
game::roles::buildings::CTradingBuildingRole *CC_THISCALL S4R_CTradingBuildingRole_Construct(game::roles::buildings::CTradingBuildingRole *self)
{
    game::roles::buildings::CTradingBuildingRole *const result = ::new (self) game::roles::buildings::CTradingBuildingRole(game::roles::IBuildingRole::Created{});
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
    return result;
}

game::roles::buildings::CTradingBuildingRole *CC_THISCALL S4R_CTradingBuildingRole_ConstructForLoad(
    game::roles::buildings::CTradingBuildingRole *self, io::stream::TextReader *stream)
{
    game::roles::buildings::CTradingBuildingRole *const result = (::new (self) game::roles::buildings::CTradingBuildingRole)->ConstructForLoad(*stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

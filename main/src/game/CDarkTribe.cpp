/**
 * @file CDarkTribe.cpp
 * @brief CDarkTribe: the base-part vptr store of the global object (0x0048FB20, vtable 0x005D69E0), and the vtable slots
 *        2 (0x0048F2D0), 4 (0x0048F640) and 6 (0x0048EE30).
 */

#include "game/map/TileRecord.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/CellOffsetTable.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
#include "game/CDarkTribe.hpp"
#include "game/CPlayerManager.hpp"
#include "game/roles/buildings/CDarkTempleRole.hpp"
#include "game/EntityConstants.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/map/HexDistance.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CDecoObject.hpp"
#include "game/objects/DecoKind.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "util/CRandom.hpp"
#include "game/map/Landscape.hpp"
#include "game/states/CStateGame.hpp"
#include "game/ai/CAIMain.hpp"
#include "engine/IGfxEngine.hpp"

using game::simulation::CBuilding;
using game::simulation::CObjectList;
using game::simulation::ObjectBase;
using game::simulation::ObjectFlags;
using game::simulation::ObjectKind;
using game::simulation::SettlerKind;

/* 0x0048FB20 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void CDarkTribe::SetVtableOnly()
{
    StoreVtable<kVtable>(reinterpret_cast<void *>(kInstance));
}

void CC_CDECL S4R_CDarkTribe_SetVtableOnly()
{
    CDarkTribe::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* 0x0048EE00 (stdcall, one argument: the id; ret 4; not rebuilt, only used by Slot6): the first object of the id of the
   building lists at kind 0x32; when that gives 0, the first object of kind 0x33. Its return value is the one of the last call. */
static int32_t FirstObjectOfKind32Or33(uint32_t id)
{
    int32_t r = game::buildings::CBuildingLists::Instance().FirstObject(static_cast<int>(id), 0x32);
    if (r == 0) {
        r = game::buildings::CBuildingLists::Instance().FirstObject(static_cast<int>(id), 0x33);
    }
    return r;
}

/* 0x0048EE70 (stdcall, the player and two out pointers; ret 0xC; not rebuilt; reads no ecx). The building of the player from
   FirstObjectOfKind32Or33 when it is of kind 8 and its field14 has bit 0x02000000: *building is it and *value is its dword at
   +0x58 (no name yet). Otherwise both outs are 0 and the result is false. Slot6 is the same search without the outs. */
static bool BuildingWithBit25OfPlayer(uint32_t player, ObjectBase **building, uint32_t *value)
{
    ObjectBase *obj = CObjectList::Instance()[static_cast<uint32_t>(FirstObjectOfKind32Or33(player))];
    if (obj != nullptr && obj->kind == ObjectKind::Building && obj->HasFlag(ObjectFlags::Bit25)) {
        *building = obj;
        *value = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(obj) + 0x58);
        return true;
    }
    *building = nullptr;
    *value = 0;
    return false;
}

/* hook entry: 0x0048EE00 (stdcall, one argument: the id; ret 4) */
int32_t CC_STDCALL S4R_CDarkTribe_FirstObjectOfKind32Or33(uint32_t id)
{
    const int32_t r = FirstObjectOfKind32Or33(id);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* hook entry: 0x0048EE70 (stdcall, the player and two out pointers; ret 0xC) */
bool CC_STDCALL S4R_CDarkTribe_BuildingWithBit25OfPlayer(uint32_t player, game::simulation::ObjectBase **building, uint32_t *value)
{
    const bool found = BuildingWithBit25OfPlayer(player, building, value);
    S4R_NO_TAIL_JUMP();
    return found;
}

/* the cell of a building: CBuilding::CellOfPoint4C (0x420290, the point at +0x4C) */
static uint32_t CellOfBuilding(const ObjectBase *obj)
{
    return static_cast<uint32_t>(static_cast<const CBuilding *>(obj)->CellOfPoint4C());
}

/* the low word of the 20-byte record that the cell's word selects: the word of the cell at 0x681DFC (a pointer global), then the
   dword at 0x9040FC + 20 * word (the record's first dword) */
static uint32_t TileRecordKey(uint32_t cell)
{
    const uint32_t index = game::map::Landscape::Get().TileIds()[cell];
    return game::map::TileRecord::At(index).SectorKey();
}

/* 0x0048F0C0 (thiscall, one argument: the id; ret 4; vtable slot 0). The original never reads ecx, so this is static.
   The result is eax at every exit: -1 when the object of the id is null, not a building of type 0x31, or 0x48EE70 finds no
   building of the player with bit 0x02000000; 0 when the tile record keys of the object's cell and of that building differ,
   or when 0x42F630 (called with ecx = the building's dword at +0x58 and the building) gives a value not above 0; otherwise
   that value, the object index. Then 0x454700 gives the object of that index the id, and the object gets the event
   {0x5C2524, 1, 0, id, 0, 0} through its vtable slot 20 (0x50). The EH frame is not reproduced: its one unwind action
   (0x41A220) only stores the event's vtable, and nothing runs on the normal path. */
int32_t CDarkTribe::Slot0(uint32_t id)
{
    ObjectBase *obj = CObjectList::Instance()[id];
    if (obj == nullptr || obj->kind != ObjectKind::Building || obj->type != 0x31) {
        return -1;
    }
    ObjectBase *building = nullptr;
    uint32_t value = 0;
    if (!BuildingWithBit25OfPlayer(obj->Player(), &building, &value)) {
        return -1;
    }
    if (TileRecordKey(CellOfBuilding(obj)) != TileRecordKey(CellOfBuilding(building))) {
        return 0;
    }
    /* 0x0042F630 (thiscall on the role: the building's +0x58 dword is the role, ecx of the original; ret 4): rebuilt as
       CDarkTempleRole::SearchPlayerKind35 */
    auto *role = reinterpret_cast<game::roles::buildings::CDarkTempleRole *>(static_cast<uintptr_t>(value));
    const int32_t found = static_cast<int32_t>(role->SearchPlayerKind35(building));
    if (found <= 0) {
        return 0;
    }
    ObjectBase *target = CObjectList::Instance()[static_cast<uint32_t>(found)];
    /* 0x00454700 (thiscall: the object in ecx, one argument: the id; ret 4; rebuilt as ObjectBase::GiveOwnIdTo) */
    target->GiveOwnIdTo(id);
    game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 1, 0, static_cast<int>(id), 0, 0};
    void **vtbl = *reinterpret_cast<void ***>(target);
    ((void (CC_THISCALL *)(void *, game::tasks::CEntityEvent *))vtbl[0x50 / 4])(target, &event);
    return found;
}

/* 0x0048EED0 (stdcall, one argument: the id; ret 4; does not read ecx; static). The object of the id gives its cell: the packed
   point at +0x18 (low word x, high word y, signed), the cell index y * W + x (W at 0x6829A8, the cell words at 0x681DFC), and
   the record word of that cell (TileRecordKey). The buildings of its player at kind 0x31 are walked through the word at +0x2A.
   A candidate with bit 0x02000000 whose cell (the packed point at +0x4C) has the same record word takes count = the dword at
   +0x18C of its role (the dword at +0x58). With count below 5: when count - wanted is below -1 the candidate is taken; when it is
   -1..1 it is taken if distance + 50 * (count - wanted) is below the best score (the distance is HexDistance of the offsets).
   The best starts at score 0x4000 and wanted 5; a taken candidate sets wanted = count and the score to the raw distance. The
   result is the id of the best candidate, 0 when none. */
int32_t CDarkTribe::SearchNearestId(uint32_t id)
{
    ObjectBase *obj = CObjectList::Instance()[id];
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(obj) + 0x18);
    const int32_t width = game::map::Landscape::Get().Size();
    const uint32_t x = pos & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(pos) >> 16;
    const uint32_t value = TileRecordKey(static_cast<uint32_t>(width * y) + x);
    const uint32_t player = obj->Player();

    int32_t best = 0;
    int32_t bestScore = 0x4000;
    int32_t wanted = 5;
    uint32_t candidate = static_cast<uint32_t>(game::buildings::CBuildingLists::Instance().FirstObject(static_cast<int>(player), 0x31));
    while (candidate != 0) {
        ObjectBase *cand = CObjectList::Instance()[candidate];
        if (cand->HasFlag(ObjectFlags::Bit25)) {
            const uint32_t pos2 = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const uint8_t *>(cand) + 0x4C);
            const uint32_t objectX = pos2 & 0xFFFFu;
            const int32_t objectY = static_cast<int32_t>(pos2) >> 16;
            if (TileRecordKey(static_cast<uint32_t>(width * objectY) + objectX) == value) {
                const uint8_t *role = *reinterpret_cast<const uint8_t *const *>(reinterpret_cast<const uint8_t *>(cand) + 0x58);
                const int32_t count = *reinterpret_cast<const int32_t *>(role + 0x18C);
                const int32_t dx = static_cast<int32_t>(objectX) - static_cast<int32_t>(x);
                const int32_t dy = objectY - y;
                const int32_t dist = static_cast<int32_t>(game::map::HexDistance(dx, dy));
                if (count < 5) {
                    const int32_t diff = count - wanted;
                    bool take = false;
                    if (diff < -1) {
                        take = true;
                    } else if (diff <= 1) {
                        take = dist + diff * 50 < bestScore;
                    }
                    if (take) {
                        best = static_cast<int32_t>(candidate);
                        wanted = count;
                        bestScore = dist;
                    }
                }
            }
        }
        candidate = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(cand) + 0x2A);
    }
    return best;
}

int32_t CC_STDCALL S4R_CDarkTribe_SearchNearestId(uint32_t id)
{
    int32_t result = CDarkTribe::SearchNearestId(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x00410740 (stdcall, five arguments: x, y, kind, &foundX, &foundY; ret 0x14; static, the original never reads ecx). The kind's
   count word at 0x66E5BE + 4 * kind bounds the offsets: for i from 1 below the count, the signed bytes at 0x66E6EC + 4 * i (dx)
   and + 1 (dy) give the cell (x + dx, y + dy) (no bounds check, as the original). A cell with bit 0x40 of its flags whose object
   word (0x6829A4) names an object of kind DecoObject, whose type word at +0xC is not 0xD8, gets its cell written to foundX and foundY,
   and its id is the result; else 0. The object of a null id is read at +0xC when the object is null: the original's
   access violation, kept. */
uint32_t CDarkTribe::SearchRing(int32_t x, int32_t y, uint32_t kind, int32_t *foundX, int32_t *foundY)
{
    const uint16_t count = *reinterpret_cast<const uint16_t *>(0x0066E5BEu + 4u * kind);
    const int32_t width = game::map::Landscape::Get().Size();
    const uint8_t *flags = game::map::Landscape::Get().CellFlags();
    const uint16_t *objectWords = game::map::Landscape::Get().ObjectStore();
    for (uint32_t i = 1; i < count; ++i) {
        const int32_t dx = *reinterpret_cast<const int8_t *>(0x0066E6ECu + 4u * i);
        const int32_t dy = *reinterpret_cast<const int8_t *>(0x0066E6EDu + 4u * i);
        const int32_t cx = x + dx;
        const int32_t cy = y + dy;
        const uint32_t cell = static_cast<uint32_t>(width * cy + cx);
        if ((flags[cell] & 0x40u) == 0)
            continue;
        const uint16_t id = objectWords[cell];
        if (id == 0)
            continue;
        ObjectBase *obj = CObjectList::Instance()[id];
        if (obj == nullptr || obj->kind != ObjectKind::DecoObject)
            obj = nullptr;
        const uint16_t type = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(obj) + 0xC);
        if (type != 0xD8u) {
            *foundX = cx;
            *foundY = cy;
            return id;
        }
    }
    return 0;
}

/* 0x0048F020 (stdcall, two arguments: the settler id (first) and the building id (second); ret 8; reads no ecx, so it is
   static). The settler is the object of the settler id when its kind is Settler, else null; the building is the object of the
   building id when its kind is Building, else null. Then 0x42E610 runs (thiscall on the building's role, the dword at +0x58,
   with the building and the settler id; ret 8; not rebuilt: it raises the role's counter at +0x18C). Then the settler gets the
   event {0x5C2524, 1, 0, building id, 0, 0} through its vtable slot 20 (0x50), and the result is eax of that call: the original
   sets no eax after it. Bugs of the original kept: a null building is read at +0x58 (access violation), and a null settler is
   called through its vtable (access violation); the callers never pass either. The EH frame is not reproduced: its only
   unwind action stores the event's vtable, and nothing runs on the normal path. */
uint32_t CDarkTribe::SettlerTakesBuilding(uint32_t settlerId, uint32_t buildingId)
{
    ObjectBase *settler = CObjectList::Instance()[settlerId];
    if (settler != nullptr && settler->kind != ObjectKind::Settler) {
        settler = nullptr;
    }
    ObjectBase *building = CObjectList::Instance()[buildingId];
    if (building != nullptr && building->kind != ObjectKind::Building) {
        building = nullptr;
    }
    void *role = *reinterpret_cast<void *const *>(reinterpret_cast<const uint8_t *>(building) + 0x58);
    /* the role of the building is a CDarkTempleRole (0x42E610, its counter goes up); its eax is not read here */
    reinterpret_cast<game::roles::buildings::CDarkTempleRole *>(role)->CountVisit(building, settlerId);
    game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 1, 0, static_cast<int>(buildingId), 0, 0};
    void **vtbl = *reinterpret_cast<void ***>(settler);
    return ((uint32_t(CC_THISCALL *)(void *, game::tasks::CEntityEvent *))vtbl[0x50 / 4])(settler, &event);
}

uint32_t CC_STDCALL S4R_CDarkTribe_SettlerTakesBuilding(uint32_t settlerId, uint32_t buildingId)
{
    uint32_t result = CDarkTribe::SettlerTakesBuilding(settlerId, buildingId);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x0048F1F0 (thiscall, two arguments: the id and the flag; ret 8; vtable slot 1). The result is eax at every exit: -1 when the
   object of the id is null or not a settler (kind 1); 0 when Slot6 gives no building for the settler's player (then the settler
   gets its goal, 0x454010 = GoalTable::SendOwnGoal); otherwise 1, after 0x454700 with the building's id and the event
   {0x5C2524, 2, 0, building id, flag & 0xFF, 0} through the settler's vtable slot 20 (0x50). The EH frame is not reproduced:
   its unwind action (0x41A220) only stores the event's vtable. */
int32_t CDarkTribe::Slot1(uint32_t id, uint32_t flag)
{
    ObjectBase *obj = CObjectList::Instance()[id];
    if (obj == nullptr || obj->kind != ObjectKind::Settler) {
        return -1;
    }
    /* the vtable slot 6 of this (0x48EE30, Slot6) for the settler's player */
    ObjectBase *building = Slot6(obj->Player());
    if (building == nullptr) {
        game::roles::GoalTable::SendOwnGoal(obj);
        return 0;
    }
    /* 0x00454700 (thiscall: the settler in ecx, the building's id as the argument; ret 4; rebuilt as ObjectBase::GiveOwnIdTo) */
    obj->GiveOwnIdTo(building->id);
    game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 2, 0, static_cast<int>(building->id), static_cast<int>(flag & 0xFF), 0};
    void **vtbl = *reinterpret_cast<void ***>(obj);
    ((void (CC_THISCALL *)(void *, game::tasks::CEntityEvent *))vtbl[0x50 / 4])(obj, &event);
    return 1;
}

/* 0x0048F2D0 (thiscall, one argument: the id; ret 4; vtable slot 2). The result is eax at every exit:
   0 when there is no object of the id; the object itself when it is not a settler, or it is out of action, or its type
   is not 0x37; otherwise the result of 0x48F020 (stdcall: the id and the value of 0x48EED0) when 0x48EED0 gives a value
   above 0, else the result of the vtable slot 1 of this (thiscall: the id and 0). */
uint32_t CDarkTribe::Slot2(uint32_t id)
{
    ObjectBase *obj = CObjectList::Instance()[id];
    if (obj == nullptr) {
        return 0;
    }
    if (obj->kind != ObjectKind::Settler) {
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj));
    }
    if (obj->HasFlag(ObjectFlags::OutOfAction)) {
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj));
    }
    if (obj->settlerKind != SettlerKind::Slaved_settler) {
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(obj));
    }
    /* 0x0048EED0 (stdcall, one argument: the id; ret 4; rebuilt as SearchNearestId) */
    int32_t r = SearchNearestId(id);
    if (r > 0) {
        /* 0x0048F020 (stdcall, the id and r; ret 8; rebuilt as SettlerTakesBuilding) */
        return SettlerTakesBuilding(id, static_cast<uint32_t>(r));
    }
    /* the vtable slot 1 of this (0x0048F1F0, Slot1, rebuilt; thiscall, the id and 0; the callee cleans its arguments); still
       called through its address, as the original does */
    void **vtbl = *reinterpret_cast<void ***>(this);
    return ((uint32_t(CC_THISCALL *)(CDarkTribe *, uint32_t, uint32_t))vtbl[1])(this, id, 0);
}

/* 0x0048F670 (thiscall on no object: ecx is overwritten before any read, so the member is static; four arguments: the id, x, y
   and flag; ret 0x10; no result: the eax at its exits is not read, SetDarkLandCell overwrites it). The object of the id (the
   object table 0x738A4C) must be a deco object (kind 0x20) whose type (+0x0C) is not DecoKind::Shadowherb (0xD8). Its virtual
   slot 10 (CDecoObject::ReturnOne, always 1) gives the value t. The table key k is LookupTableKeyFirst(type) when the flag's low
   byte is nonzero, else LookupTableKeySecond(type) (both cdecl, kept original). When k is positive and the cell test
   CDecoObjects::TestKindCells(x, y, k, 0, 0) holds, CDecoObjects::MarkCell(x, y, k, t, 1) runs; otherwise the event sender
   (CLogic::Current() + 0x24, its virtual slot 4) gets (0x40, 0x45, x, y, 0, 0, 0). Then the cell's flag bit 0x04 gets the
   flag's low byte (set when nonzero) unless it has that value already, and the engine's SetDarkLand runs (stdcall, the engine
   first, then x, y and the flag). The helper 0x4105E0 (CDecoObjects::RemoveCellObject, three arguments x, y, 0; ret 0xC)
   runs before the cell test. */
void CDarkTribe::SetDarkLandFromDeco(uint32_t id, uint32_t x, uint32_t y, uint32_t flag)
{
    ObjectBase *obj = CObjectList::Instance()[id];
    if (obj == nullptr || obj->kind != ObjectKind::DecoObject) {
        return;
    }
    const uint16_t type = obj->type;
    if (type == static_cast<uint16_t>(game::simulation::DecoKind::Shadowherb)) {
        return;
    }
    /* virtual slot 10 of the object (thiscall, no arguments) */
    const uint32_t t = static_cast<game::simulation::ObjectBase *>(obj)->CallGetHealth();
    const uint8_t want = static_cast<uint8_t>(flag);
    const int32_t k = (want != 0)
        ? game::simulation::CDecoObject::LookupTableKeyFirst(static_cast<int32_t>(type))
        : game::simulation::CDecoObject::LookupTableKeySecond(static_cast<int32_t>(type));

    game::simulation::CDecoObjects &decos = game::simulation::CDecoObjects::Instance();
    /* 0x004105E0: the deco manager's RemoveCellObject (x, y, flag 0); the result is not read here */
    decos.RemoveCellObject(static_cast<int32_t>(x), static_cast<int32_t>(y), 0u);
    if (k > 0 && decos.TestKindCells(static_cast<int32_t>(x), static_cast<int32_t>(y), static_cast<uint32_t>(k), 0u, 0u)) {
        decos.MarkCell(static_cast<int32_t>(x), static_cast<int32_t>(y), k, static_cast<int32_t>(t), 1);
    } else {
        /* the event sender: CLogic::Current() + 0x24, virtual slot 4 with (0x40, 0x45, x, y, 0, 0, 0) */
        void *sender = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x24);
        using SlotFourFn = void (CC_THISCALL *)(void *, int, int, int, int, int, int, int);
        reinterpret_cast<SlotFourFn>(VFUNC(sender, 4))(sender, 0x40, 0x45, static_cast<int>(x), static_cast<int>(y), 0, 0, 0);
    }

    /* the cell's flag bit 0x04 (the cell index is y * W + x, W at 0x6829A8; the flag bytes at 0x681CF0) */
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    uint8_t *flagBytes = game::map::Landscape::Get().CellFlags();
    uint8_t *cellFlag = &flagBytes[width * y + x];
    const uint8_t bit2 = static_cast<uint8_t>((*cellFlag >> 2) & 1u);
    if (bit2 == want) {
        return;
    }
    *cellFlag = (want != 0) ? static_cast<uint8_t>(*cellFlag | 0x04u) : static_cast<uint8_t>(*cellFlag & 0xFBu);

    ::engine::IGfxEngine::Current()->SetDarkLand(static_cast<int32_t>(x), static_cast<int32_t>(y), flag);
}

/* 0x0048F670 (thiscall; four arguments: the id, x, y and flag; ret 0x10; static: the original never reads ecx) */
void CC_THISCALL S4R_CDarkTribe_SetDarkLandFromDeco(CDarkTribe *self, uint32_t id, uint32_t x, uint32_t y, uint32_t flag)
{
    (void)self;
    CDarkTribe::SetDarkLandFromDeco(id, x, y, flag);
    S4R_NO_TAIL_JUMP();
}

/* 0x0048F500 (thiscall, four arguments x, y, flag and extra; ret 0x10; not virtual). The cell index is y * W + x (W at 0x6829A8).
   The cell's flag byte (0x681CF0) gets bit 0x04 set when the flag's low byte is nonzero, else cleared, unless bit 0x04 already
   has that value: then the result is (x & ~0xFF) | the old byte (the original's al at the exit) and nothing else runs. Otherwise
   the engine's SetDarkLand (the IAT entry at 0x5C1220, stdcall with the engine at 0xA32A08 as the first argument, then x, y and
   the flag) runs, and the cell's word (0x6829A4) decides:
   - a nonzero word: 0x48F670 (SetDarkLandFromDeco, the word, x, y, flag; ret 0x10);
   - a zero word: bit 6 of the cell's flag byte (the new one) gives bit6Clear. Slot7 (virtual slot 7 of this, 0x48F9A0, thiscall
     with the cell and the flag) must be true, else the function goes to the tail. With bit6Clear zero, 0x410740 (stdcall, ret
     0x14, not rebuilt: x, y, kind 3, the out pointers for foundX and foundY; it returns the found object id or 0 and writes both outs
     only when it finds one) runs; when it found an id and the cell (foundX, foundY) has bit 0x04 different from the flag's low byte
     nonzero test, 0x48F670 runs with (id, foundX, foundY, flag). With bit6Clear nonzero, the flag's low byte must be zero and extra
     positive (signed): CBuildingLists::FindManakopterSite (0x425D50, the object at 0x6E4F80; ret 0xC) runs with (x, y, extra).
   The tail always runs: the AI manager at 0x65F01C gets its virtual slot 11 (0x2C) with (0x1D, x, y, flag & 0xFF), and the
   result is eax of that call. The EH frame of the original is not in these paths. Notes: the original stores bit6Clear in the
   slot of the y argument, and reads extra from the argument slot of extra; both are local values here. */
uint32_t CDarkTribe::SetDarkLandCell(uint32_t x, uint32_t y, uint32_t flag, uint32_t extra)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint32_t cell = width * y + x;
    const uint8_t want = static_cast<uint8_t>(flag);
    uint8_t *flagBytes = game::map::Landscape::Get().CellFlags();
    const uint8_t oldFlags = flagBytes[cell];
    if (static_cast<uint8_t>((oldFlags >> 2) & 1) == want) {
        return (x & 0xFFFFFF00u) | oldFlags;
    }
    flagBytes[cell] = (want != 0) ? static_cast<uint8_t>(oldFlags | 0x04u) : static_cast<uint8_t>(oldFlags & 0xFBu);

    ::engine::IGfxEngine::Current()->SetDarkLand(static_cast<int32_t>(x), static_cast<int32_t>(y), flag);

    const uint16_t word = game::map::Landscape::Get().ObjectStore()[cell];
    if (word != 0) {
        SetDarkLandFromDeco(word, x, y, flag);
    } else {
        const uint8_t bit6Clear = static_cast<uint8_t>((~flagBytes[cell] >> 6) & 1);
        const uint32_t mask4 = (want != 0) ? 4u : 0u;
        /* virtual slot 7 of this (0x48F9A0, Slot7 of this class; thiscall, the cell and the flag; ret 8) */
        void **vtbl = *reinterpret_cast<void ***>(this);
        const uint32_t slot7 = ((uint32_t(CC_THISCALL *)(CDarkTribe *, uint32_t, uint32_t))vtbl[0x1C / 4])(this, cell, flag);
        if (static_cast<uint8_t>(slot7) != 0) {
            if (bit6Clear == 0) {
                int32_t foundX = 0;
                int32_t foundY = 0;
                const uint32_t id = SearchRing(static_cast<int32_t>(x), static_cast<int32_t>(y), 3u, &foundX, &foundY);
                if (id != 0) {
                    const uint32_t width2 = static_cast<uint32_t>(game::map::Landscape::Get().Size());
                    const uint32_t bit2 = game::map::Landscape::Get().CellFlags()[width2 * static_cast<uint32_t>(foundY) + static_cast<uint32_t>(foundX)] & 4u;
                    if (bit2 != mask4) {
                        SetDarkLandFromDeco(id, static_cast<uint32_t>(foundX), static_cast<uint32_t>(foundY), flag);
                    }
                }
            } else if (want == 0) {
                if (static_cast<int32_t>(extra) > 0) {
                    /* 0x00425D50 (thiscall on 0x6E4F80, three arguments x, y, player; ret 0xC): FindManakopterSite */
                    game::buildings::CBuildingLists::Instance().FindManakopterSite(
                        static_cast<int32_t>(x), static_cast<int32_t>(y), static_cast<int32_t>(extra));
                }
            }
        }
    }

    /* the AI manager (g_pAI at 0x65F01C): virtual slot 11 (0x2C), thiscall, four arguments: 0x1D, x, y, flag & 0xFF; ret 0x10 */
    void *ai = game::ai::CAIMain::Current();
    void **aiVtbl = *reinterpret_cast<void ***>(ai);
    return ((uint32_t(CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t))aiVtbl[0x2C / 4])(ai, 0x1Du, x, y, flag & 0xFFu);
}

/* 0x00410740: thunk to CDarkTribe::SearchRing (stdcall, ret 0x14) */
uint32_t CC_STDCALL S4R_CDarkTribe_SearchRing(int32_t x, int32_t y, uint32_t kind, int32_t *foundX, int32_t *foundY)
{
    uint32_t result = CDarkTribe::SearchRing(x, y, kind, foundX, foundY);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CDarkTribe_SetDarkLandCell(CDarkTribe *self, uint32_t x, uint32_t y, uint32_t flag, uint32_t extra)
{
    uint32_t result = self->SetDarkLandCell(x, y, flag, extra);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x0048F410 (thiscall, four arguments x, y, flag and extra; ret 0x10; not virtual). The ring of the cell (x, y): the six
   offsets (dx, dy) at 0x66E6F0 + 4k (dx at p - 1, dy at p, for p = 0x66E6F1, 0x66E6F5, ..., 0x66E705) give each neighbour
   (x', y') = (x + dx, y + dy). For a neighbour inside the map (both coordinates below W, unsigned) whose bit 0x04 differs from
   the flag's low byte, the same six offsets are walked from (x', y') (the inner pair gives (neighbourX, neighbourY) = (x' + dx, y' + dy)):
   a neighbour (neighbourX, neighbourY) inside the map whose bit 0x04 differs from the flag's low byte stops the walk, else the walk runs to its
   end and SetDarkLandCell (0x48F500) runs with (x', y', flag, extra). The eax of the original is kept at every exit:
   - the outer neighbour outside the map: -1 when y' is below W, else 0 (the sbb of the y test);
   - the neighbour's bit already equal: the flag table address plus W * y';
   - the inner stop: (neighbourX & ~0xFF) | (its flag & 4);
   - a finished walk: the result of SetDarkLandCell.
   The result is eax after the last outer neighbour. W is read again after each call, as the original does. */
uint32_t CDarkTribe::DarkLandRing(uint32_t x, uint32_t y, uint32_t flag, uint32_t extra)
{
    uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint8_t want = static_cast<uint8_t>(flag);
    uint32_t eax = 0;
    for (uintptr_t p = reinterpret_cast<uintptr_t>(game::movement::WalkTables::Spiral() + 5); p < 0x0066E709u; p += 4) {
        const int32_t xp = static_cast<int32_t>(x) + static_cast<int32_t>(reinterpret_cast<const int8_t *>(p)[-1]);
        const int32_t yp = static_cast<int32_t>(y) + static_cast<int32_t>(reinterpret_cast<const int8_t *>(p)[0]);
        const bool yIn = static_cast<uint32_t>(yp) < width;
        eax = yIn ? 0xFFFFFFFFu : 0u;
        const bool xIn = static_cast<uint32_t>(xp) < width;
        if (!(xIn && yIn)) {
            continue;
        }
        const uint8_t *flagBytes = game::map::Landscape::Get().CellFlags();
        eax = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(flagBytes)) + width * static_cast<uint32_t>(yp);
        const uint8_t cellFlag = flagBytes[width * static_cast<uint32_t>(yp) + static_cast<uint32_t>(xp)];
        if (static_cast<uint8_t>((cellFlag >> 2) & 1) == want) {
            continue;
        }
        bool stopped = false;
        for (uintptr_t q = reinterpret_cast<uintptr_t>(game::movement::WalkTables::Spiral() + 5); q < 0x0066E709u; q += 4) {
            const int32_t neighbourX = xp + static_cast<int32_t>(reinterpret_cast<const int8_t *>(q)[-1]);
            const int32_t neighbourY = yp + static_cast<int32_t>(reinterpret_cast<const int8_t *>(q)[0]);
            eax = static_cast<uint32_t>(neighbourX);
            const bool neighbourXInside = static_cast<uint32_t>(neighbourX) < width;
            const bool neighbourYInside = static_cast<uint32_t>(neighbourY) < width;
            if (!(neighbourXInside && neighbourYInside)) {
                continue;
            }
            const uint8_t f = game::map::Landscape::Get().CellFlags()[width * static_cast<uint32_t>(neighbourY) + static_cast<uint32_t>(neighbourX)];
            eax = (static_cast<uint32_t>(neighbourX) & 0xFFFFFF00u) | f;
            eax = (eax & 0xFFFFFF00u) | (f & 0x04u);
            const uint8_t bit2 = static_cast<uint8_t>((eax & 0xFFu) == 4u ? 1 : 0);
            if (bit2 != want) {
                stopped = true;
                break;
            }
        }
        if (!stopped) {
            eax = SetDarkLandCell(static_cast<uint32_t>(xp), static_cast<uint32_t>(yp), flag, extra);
            width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
        }
    }
    return eax;
}

uint32_t CC_THISCALL S4R_CDarkTribe_DarkLandRing(CDarkTribe *self, uint32_t x, uint32_t y, uint32_t flag, uint32_t extra)
{
    uint32_t result = self->DarkLandRing(x, y, flag, extra);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x0048F770 (thiscall, three arguments x, y and flag; ret 0xC). The cell index is y * W + x (W = the map width at 0x6829A8, the flag
   bytes at 0x681CF0). The cell's flag byte gets bit 0x04 set when the flag's low byte is nonzero, else cleared; when bit 0x04 already
   has that value (the bit as 0 or 1, compared with the flag's low byte as a byte, so a flag of 2 never matches) nothing runs.
   Otherwise the engine's SetDarkLand (stdcall: the engine at 0xA32A08, then x, y and the whole flag dword) runs, and the six ring
   neighbours (x + dx, y + dy), with dx at 0x66E6F0 + 4k and dy at 0x66E6F1 + 4k (k = 0..5), are visited in that order. A neighbour
   inside the map (both coordinates below W, unsigned) whose cell byte has no bit 0x40 and whose bit 0x04 differs from the flag's low
   byte gets this function again with the neighbour's coordinates. The map width and the flag table are read again for each neighbour,
   as the original does after the recursive call. The object (ecx) is not read, so the function is static. The eax the original leaves
   at the ret is not kept (void). */
void CDarkTribe::SpreadDarkLand(uint32_t x, uint32_t y, uint32_t flag)
{
    const uint8_t want = static_cast<uint8_t>(flag);
    const uint32_t cell = static_cast<uint32_t>(game::map::Landscape::Get().Size()) * y + x;
    uint8_t *const flagBytes = game::map::Landscape::Get().CellFlags();
    const uint8_t oldFlags = flagBytes[cell];
    if (static_cast<uint8_t>((oldFlags >> 2) & 1) == want) {
        return;
    }
    flagBytes[cell] = (want != 0) ? static_cast<uint8_t>(oldFlags | 0x04u) : static_cast<uint8_t>(oldFlags & 0xFBu);

    ::engine::IGfxEngine::Current()->SetDarkLand(static_cast<int32_t>(x), static_cast<int32_t>(y), flag);

    for (uintptr_t p = reinterpret_cast<uintptr_t>(game::movement::WalkTables::Spiral() + 5); p < 0x0066E709u; p += 4) {
        const int32_t xp = static_cast<int32_t>(x) + static_cast<int32_t>(reinterpret_cast<const int8_t *>(p)[-1]);
        const int32_t yp = static_cast<int32_t>(y) + static_cast<int32_t>(reinterpret_cast<const int8_t *>(p)[0]);
        const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
        if (!(static_cast<uint32_t>(xp) < width && static_cast<uint32_t>(yp) < width)) {
            continue;
        }
        const uint8_t neighbourFlags = game::map::Landscape::Get().CellFlags()[width * static_cast<uint32_t>(yp) + static_cast<uint32_t>(xp)];
        if ((neighbourFlags & 0x40u) != 0) {
            continue;
        }
        if (static_cast<uint8_t>((neighbourFlags >> 2) & 1) == want) {
            continue;
        }
        SpreadDarkLand(static_cast<uint32_t>(xp), static_cast<uint32_t>(yp), flag);
    }
}

void CC_THISCALL S4R_CDarkTribe_SpreadDarkLand(CDarkTribe *self, uint32_t x, uint32_t y, uint32_t flag)
{
    CDarkTribe::SpreadDarkLand(x, y, flag);
    S4R_NO_TAIL_JUMP();
}

/* 0x0048F330 (thiscall, three arguments a, b and flag; ret 0xC; vtable slot 3). See CDarkTribe.hpp. The loop counter is
   kept in the flag's argument slot by the original; the flag is only read once, so the counter is a local here. */
uint32_t CDarkTribe::Slot3(uint32_t a, uint32_t b, uint32_t flag)
{
    const int count = ((flag & 0xFF) != 0) ? 7 : 1;
    util::CRandom *rng = reinterpret_cast<util::CRandom *>(reinterpret_cast<uint8_t *>(static_cast<void *>(game::states::game::CStateGame::Current())) + 0x4C);
    const int8_t *offset = game::CellOffsetTable::Steps();
    for (int i = 0; i < count; ++i, offset += 4) {
        if (reinterpret_cast<uintptr_t>(offset) > 0x0066E6EDu && reinterpret_cast<uintptr_t>(offset) != 0x0066E705u) {
            if ((rng->Step() & 0xFFFF0000u) < 0x40000000u) {
                continue;
            }
        }
        const int32_t x = static_cast<int32_t>(a) + offset[-1];
        const int32_t y = static_cast<int32_t>(b) + offset[0];
        const int32_t width = game::map::Landscape::Get().Size();
        const uint8_t *flags = game::map::Landscape::Get().CellFlags();
        if ((flags[width * y + x] & 0x04) != 0) {
            continue;
        }
        const uint8_t *cells = game::map::Landscape::Get().Bytes();
        const uint8_t kind = cells[(width * y + x) * 4 + 1];
        if ((game::map::Landscape::KindFlags(kind) & 0x10) != 0) {
            continue;
        }
        if ((kind & 0xF0) == 0x20) {
            continue;
        }
        /* 0x0048F500 (ret 0x10; rebuilt as SetDarkLandCell): the pair (x, y), 1 and 0 */
        SetDarkLandCell(static_cast<uint32_t>(x), static_cast<uint32_t>(y), 1, 0);
        /* 0x0048F410 (thiscall, ret 0x10; rebuilt as DarkLandRing): the same arguments */
        DarkLandRing(static_cast<uint32_t>(x), static_cast<uint32_t>(y), 1, 0);
    }
    return 0;
}

/* 0x0048F640 (thiscall, three arguments; ret 0xC; vtable slot 4). The original calls 0x48F500 and then 0x48F410 with the
   arguments (a, b, 0, c), ecx left as this for both; the result is eax of 0x48F410. */
uint32_t CDarkTribe::Slot4(uint32_t a, uint32_t b, uint32_t c)
{
    /* 0x0048F500 (ret 0x10; rebuilt as SetDarkLandCell) */
    SetDarkLandCell(a, b, 0, c);
    /* 0x0048F410 (thiscall, ret 0x10; rebuilt as DarkLandRing) */
    return DarkLandRing(a, b, 0, c);
}

/* 0x0048EE30 (thiscall, one argument: the id; ret 4; vtable slot 6). The building of the id from FirstObjectOfKind32Or33,
   when its kind is 8 and its field14 has bit 0x02000000; null otherwise. */
ObjectBase *CDarkTribe::Slot6(uint32_t id)
{
    uint32_t cell = static_cast<uint32_t>(FirstObjectOfKind32Or33(id));
    ObjectBase *obj = CObjectList::Instance()[cell];
    if (obj != nullptr && obj->kind == ObjectKind::Building && obj->HasFlag(ObjectFlags::Bit25)) {
        return obj;
    }
    return nullptr;
}

/* one search of Slot5 (0x0048F840), for the player and the kind: the chain of the building lists from FirstObject (0x426020),
   each link being the word at +0x2A of the building. The chain stops at 0 (the end), and the search also ends (true, as the
   original falls through to its next search) when an entry is null or not a building (kind 8). A building with bit 0x03000000
   (UnderConstruction or Bit25) that lies nearer than radius to (x, y) (HexDistance of the offset of its cell) makes it false. */
static bool BuildingNearerThan(int player, int kind, uint32_t x, uint32_t y, int radius)
{
    uint32_t id = static_cast<uint32_t>(game::buildings::CBuildingLists::Instance().FirstObject(player, kind));
    while (id != 0) {
        ObjectBase *obj = CObjectList::Instance()[id];
        if (obj == nullptr || obj->kind != ObjectKind::Building) {
            return true;
        }
        if (obj->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25)) {
            const int dx = static_cast<int>(x - static_cast<uint32_t>(obj->pos.X()));
            const int dy = static_cast<int>(y - static_cast<uint32_t>(obj->pos.Y()));
            if (game::map::HexDistance(dx, dy) < radius) {
                return false;
            }
        }
        /* the next id of the chain: the word at +0x2A of the building (no name in ObjectBase yet) */
        id = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const uint8_t *>(obj) + 0x2A);
    }
    return true;
}

/* 0x0048F840 (thiscall, three arguments: the player, x, y; ret 0xC; vtable slot 5). See CDarkTribe.hpp. The map width W at
   0x6829A8 bounds x and y: both must lie in 0x10 <= v < W - 0x10 (unsigned compares). Then for each player i from 1 to the
   count (0x7D207C) whose race (CPlayerInfo +4) is 3, the radius is 0x28 when i is the player and 0x3C otherwise, and the two
   searches (kind 0x32, then kind 0x33) run; a false from either returns false. Returns al: the original's eax is not kept. */
bool CDarkTribe::Slot5(uint32_t player, uint32_t x, uint32_t y)
{
    const uint32_t span = static_cast<uint32_t>(game::map::Landscape::Get().Size() - 0x20);
    if ((x - 0x10) >= span || (y - 0x10) >= span) {
        return false;
    }
    const int count = game::CPlayerManager::NumPlayers();
    for (int i = 1; i <= count; ++i) {
        if (game::CPlayerManager::Info(i).race != 3) {
            continue;
        }
        const int radius = (static_cast<uint32_t>(i) != player) ? 0x3C : 0x28;
        if (!BuildingNearerThan(i, 0x32, x, y, radius)) {
            return false;
        }
        if (!BuildingNearerThan(i, 0x33, x, y, radius)) {
            return false;
        }
    }
    return true;
}

/* 0x0048F9A0 (thiscall, two arguments: the cell and the flag byte; ret 8; vtable slot 7). See CDarkTribe.hpp. The mask is
   0x40 for a nonzero flag and 0x48 for zero; wantBit2 is 4 or 0 the same way. The six neighbours are cell + the table at
   0x681E20 (in the order of the table). A first pass counts the neighbours whose flag bit 0 is set (occupied) and keeps the
   last direction whose cell has a kind above 8 (when the centre's bit 0x40 is set, or the neighbour has bit 8). Then, if fewer
   than six are occupied and a direction was kept, a walk of at most 0x4000 steps goes round the ring starting after that
   direction: an occupied neighbour (bit 0 set) must pass the mask, and count goes up; an empty one must match the bit 4 rule
   and the mask, and count goes down; the walk ends false when a check fails, and true when it comes back to the cell with
   count below zero. Returns al = (count < 0) at that point; every other exit is 0. */
bool CDarkTribe::Slot7(uint32_t cell, uint8_t flag)
{
    const uint8_t *flags = game::map::Landscape::Get().CellFlags();
    const uint8_t *cells = game::map::Landscape::Get().Bytes();
    const int32_t *ring = game::movement::WalkTables::NearOffsets();
    const uint32_t mask = (flag != 0) ? 0x40u : 0x48u;
    const uint32_t bit2 = (flag != 0) ? 4u : 0u;

    const uint8_t centre = flags[cell];
    if ((mask & centre) == 0) {
        return false;
    }
    const bool centreBit6Clear = (centre & 0x40) == 0;

    int32_t lastDir = -1;
    int32_t occupied = 0;
    for (int k = 0; k < 6; ++k) {
        const uint32_t n = cell + static_cast<uint32_t>(ring[k]);
        const uint8_t f = flags[n];
        if ((f & 1) == 0) {
            continue;
        }
        ++occupied;
        if (cells[n * 4 + 1] <= 8) {
            continue;
        }
        if (!centreBit6Clear || (f & 8) != 0) {
            lastDir = k;
        }
    }
    if (!(occupied < 6 && lastDir >= 0)) {
        return false;
    }

    int32_t count = 1;
    int32_t dir = (lastDir == 5) ? 0 : lastDir + 1;
    for (int32_t j = 0; j < 0x4000; ++j) {
        const uint32_t n = cell + static_cast<uint32_t>(ring[dir]);
        const uint8_t f = flags[n];
        if ((f & 1) != 0) {
            if ((mask & f) == 0) {
                return false;
            }
            ++count;
            dir = (dir == 5) ? 0 : dir + 1;
            continue;
        }
        if ((f & 4) != bit2) {
            return false;
        }
        if ((mask & f) == 0) {
            return false;
        }
        --count;
        dir = (dir == 0) ? 5 : dir - 1;
        if (n == cell) {
            return count < 0;
        }
    }
    return false;
}

int32_t CC_THISCALL S4R_CDarkTribe_Slot0(CDarkTribe *self, uint32_t id)
{
    /* static member: the object is not read */
    (void)self;
    int32_t result = CDarkTribe::Slot0(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CDarkTribe_Slot1(CDarkTribe *self, uint32_t id, uint32_t flag)
{
    int32_t result = self->Slot1(id, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CDarkTribe_Slot2(CDarkTribe *self, uint32_t id)
{
    uint32_t result = self->Slot2(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CDarkTribe_Slot3(CDarkTribe *self, uint32_t a, uint32_t b, uint32_t flag)
{
    uint32_t result = self->Slot3(a, b, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CDarkTribe_Slot4(CDarkTribe *self, uint32_t a, uint32_t b, uint32_t c)
{
    uint32_t result = self->Slot4(a, b, c);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CDarkTribe_Slot5(CDarkTribe *self, uint32_t player, uint32_t x, uint32_t y)
{
    bool result = self->Slot5(player, x, y);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CDarkTribe_Slot7(CDarkTribe *self, uint32_t cell, uint8_t flag)
{
    /* static member: the object is not read */
    (void)self;
    bool result = CDarkTribe::Slot7(cell, flag);
    S4R_NO_TAIL_JUMP();
    return result;
}

ObjectBase *CC_THISCALL S4R_CDarkTribe_Slot6(CDarkTribe *self, uint32_t id)
{
    ObjectBase *result = self->Slot6(id);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* CGatherBuildingRole.cpp - CGatherBuildingRole (CGatherBuildingRole.hpp): 0x4254A0 (Destruct), 0x425480 (slot 2), 0x4305D0 (slot 1),
   0x425450 (slot 0), 0x430790 (slot 19), 0x430A90 (slot 11), 0x425460 (slot 10), 0x425410 (slot 13), 0x425420 (slot 14),
   0x425430 (slot 17), 0x425470 (slot 23), 0x425440 (slot 28).
   0x430630 (slot 7, the type setter with the 0x72E154 kind table).
   Also rebuilt: slot 3 (0x4307F0, the step: the state machine, see Step), slot 5 (0x430A20), slot 6 (0x4306A0) and slot 22
   (0x430AA0). Not rebuilt yet (original code): the stream constructor (0x430540). */
#include "game/movement/WalkTablesMemory.hpp"
#include "game/map/TileRecord.hpp"
#include "game/roles/buildings/BuildingFootprintTable.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "msvc6.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/buildings/CGatherBuildingRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "msvc6_stream.h"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CPileManager.hpp"
#include "resources/CGfxManager.hpp"
#include "engine/IEventEngine.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/info/CResourceCollectorInfo.hpp"
#include "game/EntityConstants.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/BlockList.hpp"
#include "game/map/BlockCell.hpp"
#include "game/animals/AnimalKind.hpp"
#include "game/roles/buildings/CFarmBuildingRole.hpp"

using game::simulation::ObjectFlags;


using game::simulation::CObjectList;

/* game globals and the vtable of the base */
#define GATHER_TYPE_COUNT_OFFSET  0x1E0                  /* byte of the type entry: the count of the type's kind, zero means none */

namespace game {
namespace roles {
namespace buildings {

/* 0x430A20 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the object;
   the building image (0x586370, the job counters at +0x4C); the base's 0x429930 (the out block and the object's group, the
   tribe-independent high nibble of +0x20); then, when the found object (the id in foundId) has byte +0x49 equal to 1, one
   record (0x41A2A0) at out+0x218. The out block's layout is not named yet. */
void game::roles::buildings::CGatherBuildingRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    StoreBaseImages(record, building.Player());
    game::simulation::DrawRecord::PileImage *next = record.piles;
    AddObjectRecord(foundId, next);
}

/* 0x51CC30 (cdecl, five arguments: x, y, radius, checkKind, cellRecord). The nearest object to (x, y) within the radius, among the
   objects of the 5 x 5 block window of BlockList::Collect. A block's object list starts at the word 20 * blockIndex of 0x9A469C
   (blockIndex = by * 64 + bx) and continues through each object's nextId (+0x1E). An object counts when the high word of its tile
   record (0x9040FC + 20 * tile word, the tile at y * width + x, width at 0x6829A8, tile words at 0x681DFC) equals cellRecord, and,
   when checkKind is set, when KindFlag of its type is not zero. The distance is |dx| + |dy| when dx and dy have different signs,
   otherwise max(|dx|, |dy|); only a strictly smaller distance replaces the best. Returns the best object's packed position, or -1
   when the best distance is larger than the radius. */
int32_t CGatherBuildingRole::FindNearest(int x, int y, int32_t radius, bool checkKind, uint32_t cellRecord)
{
    game::map::BlockList list;
    list.Collect(x, y, radius);
    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t *const cellWords = game::map::Landscape::Get().TileIds();
    int32_t bestDistance = 0x4000;
    int32_t bestPos = -1;
    for (uint32_t i = 0; i < list.count; ++i) {
        const game::map::BlockCell &block = list.cells[i];
        const uint32_t blockIndex = static_cast<uint32_t>((block.y << 6) + block.x);
        uint16_t id = *reinterpret_cast<const uint16_t *>(::game::movement::WalkTablesMemory::Instance().FirstCell() + 0xC + 20u * blockIndex);
        while (id != 0) {
            game::simulation::ObjectBase *obj = CObjectList::Instance()[id];
            const int32_t pos = static_cast<int32_t>(obj->pos);
            const int32_t objX = pos & 0xFFFF;
            const int32_t objY = pos >> 16;
            const uint16_t tile = cellWords[objY * width + objX];
            const game::map::TileRecord &record = game::map::TileRecord::At(tile);
            bool ok = record.EcoSectorIndex() == cellRecord;
            if (ok && checkKind)
                ok = game::animals::KindFlag(obj->type) != 0;
            if (ok) {
                const int32_t dx = objX - x;
                const int32_t dy = objY - y;
                const int32_t ax = dx < 0 ? -dx : dx;
                const int32_t ay = dy < 0 ? -dy : dy;
                const int32_t distance = ((dx ^ dy) < 0) ? ax + ay : (ax < ay ? ay : ax);
                if (distance < bestDistance) {
                    bestDistance = distance;
                    bestPos = pos;
                }
            }
            id = obj->nextId;
        }
    }
    return bestDistance <= radius ? bestPos : -1;
}

/* 0x4307F0 (thiscall, one argument: the building; ret 4): virtual slot 3, the step of the gather (the state machine in
   active, +0x04). The original's EH frame (fs:[0], FuncInfo 0x60ECB0, no try block) only unwinds and is not reproduced, and
   neither are its state writes. Selected objects get slot 22 with the flag 1 first. The states:
   1: slot 30 (AcquireTarget) with the building; true makes the state 3, false registers the building with 0x1F.
   2: flag05 above the type entry's count at +0x1E0 (unsigned): flag05 = 0, state 3, register 1; otherwise flag05 + 1 and
      register 0x0E.
   3: candidateValue and candidatePosition are cleared; when hasTarget is set and the building has Working, the found object (foundId) gives its
      slot 10 (signed compare with 8). Below 8 and the building type 7: the cell record of the building point (0x4202D0)
      goes to 0x51CC30 with the type entry's dword at +0x1EC; a result other than -1 is looked up in the cell table
      (0x681E08) and kept in candidateValue and candidatePosition when that object is of kind Animal with UnderConstruction or Bit25 set. Other types:
      slot 26 (flag 0). When candidatePosition is zero the building registers 0x1F. Otherwise the target loses Visible, the cell
      byte 0x681CF0 + the position gets 0x20, and the target's slot 20 gets the CEntityEvent {event 6 when candidateValue is zero,
      else 5; type 0; data0 0; data1 candidateValue; data2 candidatePosition}. */
void CGatherBuildingRole::Step(game::simulation::CBuilding *building)
{
    if (building->HasFlag(ObjectFlags::Selected))
        CallSlot22(building, 1);

    switch (active) {
    case 1:
        if (AcquireTarget(building))
            active = 3;
        else
            building->RegisterForLogicUpdate(0x1F);
        break;
    case 2: {
        const uint8_t count = *(reinterpret_cast<uint8_t *>(typeEntry) + GATHER_TYPE_COUNT_OFFSET);
        if (flag05 > count) {
            flag05 = 0;
            active = 3;
            building->RegisterForLogicUpdate(1);
        } else {
            flag05 = static_cast<uint8_t>(flag05 + 1);
            building->RegisterForLogicUpdate(0x0E);
        }
        break;
    }
    case 3: {
        candidateValue = 0;
        candidatePosition = 0;
        if (hasTarget != 0 && building->HasFlag(ObjectFlags::Working)) {
            game::simulation::ObjectBase *found = CObjectList::Instance()[foundId];
            const int32_t slot10 = reinterpret_cast<int32_t (CC_THISCALL *)(void *)>(VFUNC(found, 10))(found);
            if (slot10 < game::simulation::CPile::kCapacity) {
                if (building->type == 7) {
                    const uint32_t cellRecord = building->CellRecordHighWord();
                    const uint32_t point = static_cast<uint32_t>(building->point50);
                    const int32_t res = FindNearest(
                        static_cast<int32_t>(point & 0xFFFF), static_cast<int32_t>(point) >> 16,
                        static_cast<int32_t>(*reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(typeEntry) + 0x1EC)), true, cellRecord);
                    if (res != -1) {
                        const int32_t cellWidth = game::map::Landscape::Get().Size();
                        const int32_t cellIndex = (res >> 16) * cellWidth + (res & 0xFFFF);
                        const uint16_t cellWord = game::map::Landscape::Get().CellWords()[cellIndex];
                        game::simulation::ObjectBase *cellObj = CObjectList::Instance()[cellWord];
                        if (cellObj != nullptr && cellObj->kind == game::simulation::ObjectKind::Animal
                            && cellObj->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25)) {
                            candidateValue = cellWord;
                            candidatePosition = res;
                        }
                    }
                } else {
                    SearchCandidate(building, 0);
                }
            }
        }
        if (candidatePosition == 0) {
            building->RegisterForLogicUpdate(0x1F);
            break;
        }
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        target->RemoveFlag(ObjectFlags::Visible);
        const int32_t flagWidth = game::map::Landscape::Get().Size();
        uint8_t *cellFlags = game::map::Landscape::Get().CellFlags();
        cellFlags[(candidatePosition >> 16) * flagWidth + (candidatePosition & 0xFFFF)] |= 0x20;
        game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, candidateValue == 0 ? 6 : 5, 0, 0, static_cast<int>(candidateValue), candidatePosition};
        target->CallPostEvent(&event);
        break;
    }
    default:
        break;
    }
}

/* 0x4254A0 (thiscall, no arguments; ret 0): the destructor body, stores the IBuildingRole vptr */
void CGatherBuildingRole::Destruct()
{
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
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
void CGatherBuildingRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    stream << (char)(' ');
    stream << (unsigned)(1);
    stream << (char)(' ');
    stream << (char)(' ');
    stream << (uint16_t)(foundId);
    stream << (char)(' ');
}

/* 0x425450 (thiscall, no arguments; ret 0): virtual slot 0 */
int CGatherBuildingRole::TypeId()
{
    return CGatherBuildingRole::GlobalTypeId();
}

/* 0x430790 (thiscall, two arguments: the building object and the object id; ret 8): virtual slot 19 */
bool CGatherBuildingRole::Start(game::simulation::ObjectBase *building, int id)
{
    hasTarget = 1;
    targetId = (uint16_t)id;
    game::simulation::ObjectBase *target = CObjectList::Instance()[id];
    target->RemoveFlag(ObjectFlags::Visible);
    uint8_t kindCount = *(reinterpret_cast<uint8_t *>(typeEntry) + GATHER_TYPE_COUNT_OFFSET);
    if (kindCount != 0) {
        flag05 = 0;
        building->RegisterForLogicUpdate(0x0E);
        active = 2;
    } else {
        building->RegisterForLogicUpdate(0x1F);
    }
    return true;
}

/* 0x430AA0 (thiscall, two arguments: the object and the flag; ret 8): virtual slot 22. The original's EH frame (fs:[0]) is not
   reproduced: its FuncInfo (0x60ECE0) has no try block, so the frame only unwinds, and no local object needs a destructor here.
   The same code as the farm's slot 22 (0x430310) except one store: the byte 0x793F2E = 0xFF, made here before the byte +0x1D is
   read. The state goes to the info record CResourceCollectorInfo (0x793F20); the objects are looked up by foundId (+0x17C).
   The store of 0 at esp+0x20 before the call is the EH state write, not reproduced (as in the farm). */
void CGatherBuildingRole::Slot22(game::simulation::ObjectBase *obj, uint8_t flag)
{
    using game::buildings::CBuildingLists;
    using game::info::CResourceCollectorInfo;

    CResourceCollectorInfo::Instance().firstDword = 2;                              /* 0x793F24 */
    game::roles::buildings::CFarmBuildingRole::StatRace() = static_cast<uint8_t>(obj->Race());             /* the low nibble of the object's byte +0x20 */
    game::roles::buildings::CFarmBuildingRole::StatTypeLow() = static_cast<uint8_t>(obj->type);               /* the low byte of the object's word +0xC */
    game::roles::buildings::CFarmBuildingRole::StatByteB() = 1;
    game::roles::buildings::CFarmBuildingRole::StatByteD() = 1;
    game::roles::buildings::CFarmBuildingRole::StatWorking() = obj->HasFlag(ObjectFlags::Working) ? 1 : 0;      /* bit 12 of the object's flags (+0x14) */

    /* the building counts of the object's player and kind: mode 0 (under construction), then mode 1 (finished) */
    const int32_t player = static_cast<int32_t>(obj->Player());
    const int32_t kind = static_cast<int32_t>(obj->type);
    game::roles::buildings::CFarmBuildingRole::StatCount0() = static_cast<uint8_t>(CBuildingLists::Instance().CountOf(player, kind, 0));
    game::roles::buildings::CFarmBuildingRole::StatCount1() = static_cast<uint8_t>(CBuildingLists::Instance().CountOf(player, kind, 1));
    game::roles::buildings::CFarmBuildingRole::StatByteE() = 0xFF;

    game::roles::buildings::CFarmBuildingRole::StatByteA() = hasTarget;
    if (hasTarget != 0)
        game::roles::buildings::CFarmBuildingRole::StatFootprint() = reinterpret_cast<const uint8_t *>(typeEntry)[0x1DE];

    /* the object of foundId: its virtual slot 10, then slot 15 (both return a byte; the object is looked up again) */
    using ByteGetter = uint8_t (CC_THISCALL *)(void *);
    game::simulation::ObjectBase *target = CObjectList::Instance()[foundId];
    game::roles::buildings::CFarmBuildingRole::StatSlot10() = reinterpret_cast<ByteGetter>(VFUNC(target, 10))(target);
    target = CObjectList::Instance()[foundId];
    game::roles::buildings::CFarmBuildingRole::StatSlot15() = reinterpret_cast<ByteGetter>(VFUNC(target, 15))(target);

    engine::CEvn_Event ev(flag != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(&CResourceCollectorInfo::Instance())));
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* 0x4306A0 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the gather. The base init (0x42A160), then the
   pile of the type entry's first item is created at the object's cell plus the item's offsets (CPileManager::Create, with zero for
   the amount and the flags); foundId gets its id; the pile gets the object's id (0x41A400); candidateCallback comes from the record of the kind
   (the dword table at 0x72E154); the object is registered for the logic update with 2 and, when selected, slot 22 runs. */
void CGatherBuildingRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);
    active = 1;
    searchWrapPending = 0;
    foundId = 0;

    const uint8_t *tbl = reinterpret_cast<const uint8_t *>(typeEntry);
    int32_t width = game::map::Landscape::Get().Size();
    int32_t cell = static_cast<int32_t>(obj->CellIndex());
    int32_t x = cell % width;
    int32_t y = cell / width;
    int id = game::simulation::CPileManager::Instance()->Create(
        x + static_cast<int8_t>(tbl[0x3C]),
        y + static_cast<int8_t>(tbl[0x3D]),
        static_cast<uint8_t>(static_cast<int8_t>(tbl[0x3E])),
        0,
        static_cast<unsigned>(static_cast<int8_t>(tbl[0x3F])),
        0, 0, 0, 0);
    foundId = static_cast<uint16_t>(id);
    GivePileToOwner(CObjectList::Instance()[foundId], obj->id);

    const game::RaceKind kind = obj->Race();
    const uint32_t typeIndex = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(tbl[0x1DE])) + 70 * static_cast<int32_t>(static_cast<unsigned>(kind)));
    uint8_t *record = game::roles::SettlerTypeEntry::At(typeIndex).Record();
    candidateCallback = *reinterpret_cast<uint32_t *>(record);

    obj->RegisterForLogicUpdate(2);
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 0);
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

/* 0x430630 (thiscall, one argument: the building object; ret 4): virtual slot 7, the type setter (see the header) */
void CGatherBuildingRole::SetType(game::simulation::ObjectBase *building)
{
    const game::RaceKind a = building->Race();
    uint32_t e = 83 * static_cast<unsigned>(a) + building->type;
    typeEntry = game::roles::buildings::BuildingFootprintTable::Records() + 848 * e;
    int32_t kind = static_cast<int8_t>(reinterpret_cast<uint8_t *>(typeEntry)[0x1DE]);
    const uint32_t idx = static_cast<uint32_t>(kind + 70 * static_cast<int32_t>(a));
    const uint8_t *record = game::roles::SettlerTypeEntry::At(idx).Record();
    candidateCallback = *reinterpret_cast<const uint32_t *>(record);
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL void S4R_CGatherBuildingRole_Destruct(game::roles::buildings::CGatherBuildingRole *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CGatherBuildingRole *S4R_CGatherBuildingRole_ScalarDeleting(game::roles::buildings::CGatherBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x430540 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
   the base load; the unwind action is IBuildingRole::SetVtableOnly (0x41D840). Then the vtable 0x5C4D28, the version (must be 1)
   and the word foundId. */
game::roles::buildings::CGatherBuildingRole *game::roles::buildings::CGatherBuildingRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);
    msvc6::UnwindGuard onThrow([this] { IBuildingRole::SetVtableOnly(); });
    *reinterpret_cast<uintptr_t *>(this) = 0x005C4D28u;

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (&foundId);
    onThrow.Dismiss();
    return this;
}

game::roles::buildings::CGatherBuildingRole *CC_THISCALL S4R_CGatherBuildingRole_ConstructForLoad(game::roles::buildings::CGatherBuildingRole *self, void *stream)
{
    game::roles::buildings::CGatherBuildingRole *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_CGatherBuildingRole_Dump(game::roles::buildings::CGatherBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CGatherBuildingRole_TypeId(game::roles::buildings::CGatherBuildingRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CGatherBuildingRole_Start(game::roles::buildings::CGatherBuildingRole *self, game::simulation::ObjectBase *building, int id)
{
    auto result = self->Start(building, id);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CGatherBuildingRole_ReturnTrueSlot11(game::roles::buildings::CGatherBuildingRole *self)
{
    auto result = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CGatherBuildingRole_ReturnTrueSlot10(game::roles::buildings::CGatherBuildingRole *self)
{
    auto result = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGatherBuildingRole_ReturnZeroSlot13(game::roles::buildings::CGatherBuildingRole *self, int unused)
{
    auto result = self->ReturnZeroSlot13(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGatherBuildingRole_FoundIdSlot14(game::roles::buildings::CGatherBuildingRole *self, int unused)
{
    auto result = self->FoundIdSlot14(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGatherBuildingRole_StepAndDraw(game::roles::buildings::CGatherBuildingRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGatherBuildingRole_NoOpSlot17(game::roles::buildings::CGatherBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGatherBuildingRole_NoOpSlot23(game::roles::buildings::CGatherBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CGatherBuildingRole_ReturnSixSlot28(game::roles::buildings::CGatherBuildingRole *self)
{
    auto result = self->ReturnSixSlot28();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGatherBuildingRole_SetType(game::roles::buildings::CGatherBuildingRole *self, game::simulation::ObjectBase *building)
{
    self->SetType(building);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGatherBuildingRole_Slot6(game::roles::buildings::CGatherBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGatherBuildingRole_Slot22(game::roles::buildings::CGatherBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag)
{
    self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGatherBuildingRole_Step(game::roles::buildings::CGatherBuildingRole *self, game::simulation::CBuilding *building)
{
    self->Step(building);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_CDECL S4R_CGatherBuildingRole_FindNearest(int x, int y, int32_t radius, int checkKind, uint32_t cellRecord)
{
    return game::roles::buildings::CGatherBuildingRole::FindNearest(x, y, radius, static_cast<uint8_t>(checkKind) != 0, cellRecord);
}

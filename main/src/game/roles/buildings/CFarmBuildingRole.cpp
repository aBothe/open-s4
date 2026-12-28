/* CFarmBuildingRole.cpp - CFarmBuildingRole (CFarmBuildingRole.hpp): 0x4256C0 (slot 2, the scalar deleting destructor),
   0x4256E0 (its body), 0x425680 (slot 0), 0x425690 (slot 10), 0x4256A0 (slot 11), 0x425640 (slot 13), 0x425650 (slot 14),
   0x425660 (slot 17), 0x430480 (slot 18), 0x4256B0 (slot 23), 0x425670 (slot 28), 0x42FD70 (slot 1, the dump), 0x42FDD0
   (slot 7, the footprint lookup), slot 5 (0x4302A0, below). Not rebuilt: see the header. */
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/buildings/CFarmBuildingRole.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/buildings/BuildingFootprintTable.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CPileManager.hpp"
#include "resources/CGfxManager.hpp"
#include "engine/IEventEngine.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/info/CResourceCollectorInfo.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CDecoObjects.hpp"

using game::simulation::ObjectFlags;


using game::simulation::CObjectList;

/* game globals and original functions */
#define FARM_FOOTPRINT_SIZE       848u                                     /* the size of a footprint record */
#define FARM_FOOTPRINT_KIND       83u                                      /* the index step of the object's kind (byte +0x20 & 0xF) */
#define FARM_SLOT28_VALUE         8                                        /* the value of slot 28 */

namespace game {
namespace roles {
namespace buildings {

/* 0x4302A0 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The same body as the gather role's
   slot 5 (0x430A20): the base step (slot 4), the building image (0x586370), the base's 0x429930, and one record (0x41A2A0 at
   out+0x218) when the object (objectId, +0x17C) has byte +0x49 equal to 1. The out block's layout is not named yet. */
void game::roles::buildings::CFarmBuildingRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    StoreBaseImages(record, building.Player());
    game::simulation::DrawRecord::PileImage *next = record.piles;
    AddObjectRecord(objectId, next);
}

/* 0x42FFC0 (thiscall, one argument: the object; ret 4): virtual slot 3, the step of the farm (the state machine in active, +0x04).
   The original's EH frame (fs:[0], FuncInfo 0x60EC30, no try block) only unwinds and is not reproduced, and neither are its state
   writes. Selected objects get slot 22 with the flag 1 first. The states:
   1: slot 30 (AcquireTarget); true makes the state 3, false registers the object with 0x1F.
   2: the same as the gather's state 2, with the footprint's count at +0x1E0.
   3: needs hasTarget set and the object's Working flag; then candidateCallback = the first dword of the record of the kind (the dword table at
      0x72E154, index 11 * the footprint's signed byte +0x1DE + 770 * the object's race). When the target (objectId) has slot 10
      below 8 and slot 26 (flag 0) is true: the target (targetId) gets Visible, its slot 20 gets the CEntityEvent {event 5, type 0,
      data0 0, data1 candidateValue, data2 candidatePosition}, and slot 18 runs with (object, 1). Otherwise candidateCallback becomes the record's dword +8,
      slot 26 runs with flag 1 (false registers 0x1F), and the cell of the target's position (the pile of targetId, its race and
      type give the record) goes to the helpers 0x40EE20 and 0x40EB20 (on the object at 0x682A38); the pile gets Visible and its
      slot 20 gets the CEntityEvent {event 6, type 0, data0 0, data1 the result of 0x40EE20, data2 candidatePosition}; then slot 18 runs
      with (object, 1). */
void CFarmBuildingRole::Step(game::simulation::ObjectBase *obj)
{
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 1);

    switch (active) {
    case 1:
        if (AcquireTarget(static_cast<game::simulation::CBuilding *>(obj)))
            active = 3;
        else
            obj->RegisterForLogicUpdate(0x1F);
        break;
    case 2: {
        if (flag05 > footprint[0x1E0]) {
            flag05 = 0;
            active = 3;
            obj->RegisterForLogicUpdate(1);
        } else {
            flag05 = static_cast<uint8_t>(flag05 + 1);
            obj->RegisterForLogicUpdate(0x0E);
        }
        break;
    }
    case 3: {
        if (hasTarget == 0 || !obj->HasFlag(ObjectFlags::Working)) {
            obj->RegisterForLogicUpdate(0x1F);
            break;
        }
        const game::RaceKind kind = obj->Race();
        const uint32_t typeIndex = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(footprint[0x1DE])) + 70 * static_cast<int32_t>(kind));
        const uint8_t *record = game::roles::SettlerTypeEntry::At(typeIndex).Record();
        candidateCallback = *reinterpret_cast<const uint32_t *>(record);

        game::simulation::ObjectBase *target = CObjectList::Instance()[objectId];
        const int32_t slot10 = reinterpret_cast<int32_t (CC_THISCALL *)(void *)>(VFUNC(target, 10))(target);
        if (slot10 < game::simulation::CPile::kCapacity && SearchCandidate(static_cast<game::simulation::CBuilding *>(obj), 0)) {
            game::simulation::ObjectBase *t = CObjectList::Instance()[targetId];
            t->AddFlag(ObjectFlags::Visible);
            game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 5, 0, 0, static_cast<int>(candidateValue), candidatePosition};
            t->CallPostEvent(&event);
            CallSlot18(static_cast<int>(reinterpret_cast<uintptr_t>(obj)), 1);
            break;
        }

        /* the second store of candidateCallback, then slot 26 with the flag 1 */
        candidateCallback = *reinterpret_cast<const uint32_t *>(record + 8);
        if (!SearchCandidate(static_cast<game::simulation::CBuilding *>(obj), 1)) {
            obj->RegisterForLogicUpdate(0x1F);
            break;
        }

        game::simulation::ObjectBase *pile = CObjectList::Instance()[targetId];
        const int32_t pileKind = static_cast<int32_t>(pile->Race());
        const game::roles::SettlerTypeEntry &pileEntry = game::roles::SettlerTypeEntry::At(static_cast<uint32_t>(static_cast<int32_t>(pile->type) + 70 * pileKind));
        const uint8_t *pileRecord = pileEntry.Record();
        const int32_t offX = static_cast<int8_t>(pileRecord[0x0D]);
        const int32_t offY = static_cast<int8_t>(pileRecord[0x0E]);
        /* the entry of the pile's type: its byte +6 is the first argument of 0x40EE20 (read as the original reads it) */
        const uint8_t slotByte6 = pileEntry.pileSlotArg;
        const int32_t cellY = (candidatePosition >> 16) - offY;
        const int32_t cellX = (candidatePosition & 0xFFFF) - offX;
        const int32_t cellWidth = game::map::Landscape::Get().Size();
        const uint8_t *cells = game::map::Landscape::Get().Bytes();
        const uint8_t cellByte = cells[(cellWidth * cellY + cellX) * 4 + 1];
        const uint32_t helperResult = game::simulation::CDecoObjects::ChooseCode(slotByte6, static_cast<uint32_t>(pileKind), cellByte);
        game::simulation::CDecoObjects::Instance().MarkKindCells(cellX, cellY, helperResult, 0u);
        pile->AddFlag(ObjectFlags::Visible);
        game::simulation::ObjectBase *t2 = CObjectList::Instance()[targetId];
        game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 6, 0, 0, static_cast<int>(helperResult), candidatePosition};
        t2->CallPostEvent(&event);
        CallSlot18(static_cast<int>(reinterpret_cast<uintptr_t>(obj)), 1);
        break;
    }
    default:
        break;
    }
}

/* 0x42FE10 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the farm. The base init (0x42A160), then the
   pile of the footprint's first item is created at the object's cell plus the item's offsets (CPileManager::Create); the pile gets the
   object's id (0x41A400); the pile is hidden when its byte +0x49 is 1; candidateCallback comes from the record of the kind (the dword table at
   0x72E154); the object is registered for the logic update with 2 and, when selected, slot 22 runs. Both stores to candidateCallback are kept:
   the second (record + 8) is the one that stays. */
void CFarmBuildingRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);
    active = 1;
    searchWrapPending = 0;
    objectId = 0;

    const uint8_t *tbl = footprint;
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
        static_cast<uint8_t>(static_cast<int8_t>(tbl[0x40])),
        static_cast<uint8_t>(static_cast<int8_t>(tbl[0x41])),
        static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(tbl + 0x44)),
        static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(tbl + 0x48)));
    objectId = static_cast<uint16_t>(id);

    game::simulation::ObjectBase *pile = CObjectList::Instance()[objectId];
    GivePileToOwner(pile, obj->id);
    if (static_cast<game::simulation::CPile *>(pile)->byte49 == 1)
        pile->RemoveFlag(ObjectFlags::Visible);

    const game::RaceKind kind = obj->Race();
    const uint32_t typeIndex = static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(tbl[0x1DE])) + 70 * static_cast<int32_t>(static_cast<unsigned>(kind)));
    uint8_t *record = game::roles::SettlerTypeEntry::At(typeIndex).Record();
    candidateCallback = *reinterpret_cast<uint32_t *>(record);
    candidateCallback = *reinterpret_cast<uint32_t *>(record + 8);

    obj->RegisterForLogicUpdate(2);
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 0);
}

/* 0x42FF50 (thiscall, two arguments: the object and the object id; ret 8): virtual slot 19, the start of the farm's work on the
   object id. The byte +0x1D becomes 1 with the target id when it was 0. The target (a pile) gets its byte +0x46 = 10 and loses the
   visible flag. The object is registered for the logic update with 0x0E (the footprint's count at +0x1E0 is not zero; the byte +5
   is cleared) or 0x1F. The active is 2 and slot 18 runs on the object with 0. Returns true. */
bool CFarmBuildingRole::Slot19(game::simulation::ObjectBase *obj, int id)
{
    if (hasTarget == 0) {
        hasTarget = 1;
        targetId = static_cast<uint16_t>(id);
    }
    game::simulation::CPile *target = static_cast<game::simulation::CPile *>(CObjectList::Instance()[id]);
    target->claimedItemCount = 10;
    target->RemoveFlag(ObjectFlags::Visible);

    if (footprint[0x1E0] != 0) {
        flag05 = 0;
        obj->RegisterForLogicUpdate(0x0E);
    } else {
        obj->RegisterForLogicUpdate(0x1F);
    }
    active = 2;
    CallSlot18(static_cast<int>(reinterpret_cast<uintptr_t>(obj)), 0);
    return true;
}

/* 0x430310 (thiscall, two arguments: the object and the flag; ret 8): virtual slot 22. The original's EH frame (fs:[0]) is not
   reproduced: its FuncInfo (0x60EC60) has no try block, so the frame only unwinds, and no local object needs a destructor here.
   The original stores the state of the farm in the info record CResourceCollectorInfo (0x793F20): +0x04 = 2 (firstDword); the
   bytes after it are not named yet, so they are written as globals. Then the event 0x25C (flag not zero) or 0x25A is sent with the
   record as lParam. The original's store of 0 at esp+0x20 before the call is the EH state write (the frame's state slot), not
   reproduced. */
void CFarmBuildingRole::Slot22(game::simulation::ObjectBase *obj, uint8_t flag)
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

    game::roles::buildings::CFarmBuildingRole::StatByteA() = hasTarget;
    if (hasTarget != 0)
        game::roles::buildings::CFarmBuildingRole::StatFootprint() = footprint[0x1DE];

    /* the object of the farm's objectId: its virtual slot 10, then slot 15 (both return a byte; the object is looked up again) */
    using ByteGetter = uint8_t (CC_THISCALL *)(void *);
    game::simulation::ObjectBase *target = CObjectList::Instance()[objectId];
    game::roles::buildings::CFarmBuildingRole::StatSlot10() = reinterpret_cast<ByteGetter>(VFUNC(target, 10))(target);
    target = CObjectList::Instance()[objectId];
    game::roles::buildings::CFarmBuildingRole::StatSlot15() = reinterpret_cast<ByteGetter>(VFUNC(target, 15))(target);

    engine::CEvn_Event ev(flag != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(&CResourceCollectorInfo::Instance())));
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* 0x4256E0 (thiscall, no arguments; ret 0): the destructor body */
void CFarmBuildingRole::DestructorBody()
{
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x4256C0 (thiscall, one argument: the flags; ret 4; returns the object): virtual slot 2 */
game::roles::IBuildingRole *CFarmBuildingRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        CALL_OPERATOR_DELETE((void *)this);
    return this;
}

/* 0x425680 (thiscall, no arguments; ret 0): virtual slot 0 */
int CFarmBuildingRole::TypeId()
{
    return CFarmBuildingRole::GlobalTypeId();
}

/* 0x425690 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CFarmBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x4256A0 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CFarmBuildingRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x42FD70 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is IBuildingRole::Dump (0x429070);
   then " 1 " and the word objectId (+0x17C, unsigned). */
/* 0x430480 (thiscall, two arguments: an unused int, the flag byte; ret 8): virtual slot 18. The object of the table entry
   objectId gets the bit 0x10 of its flags (field14) set when the byte is not zero, cleared otherwise. */
void CFarmBuildingRole::SetObjectFlag10(int unused, uint8_t set)
{
    (void)unused;
    game::simulation::ObjectBase *object = CObjectList::Instance()[objectId];
    if (set != 0)
        object->AddFlag(ObjectFlags::Marked);
    else
        object->RemoveFlag(ObjectFlags::Marked);
}
/* 0x42FDD0 (thiscall, one argument: the object; ret 4): virtual slot 7. The index is 83 * (byte +0x20 & 0xF) + the word at
   +0xC of the object; the record is 848 bytes. */
void CFarmBuildingRole::SelectFootprint(game::simulation::ObjectBase *obj)
{
    const game::RaceKind kind = obj->Race();
    uint16_t word0C = obj->type;
    uint32_t index = FARM_FOOTPRINT_KIND * static_cast<unsigned>(kind) + word0C;
    footprint = BuildingFootprintTable::Records() + FARM_FOOTPRINT_SIZE * index;
}

void CFarmBuildingRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (unsigned short)objectId << (char)(' ');
}

/* 0x425640 (thiscall, one argument; ret 4): virtual slot 13 */
int CFarmBuildingRole::ReturnZeroSlot13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425650 (thiscall, one argument; ret 4): virtual slot 14 */
unsigned CFarmBuildingRole::ObjectId(int unused)
{
    (void)unused;
    return objectId;
}

/* 0x425660 (thiscall, one argument; ret 4): virtual slot 17 */
void CFarmBuildingRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x4256B0 (thiscall, two arguments; ret 8): virtual slot 23 */
void CFarmBuildingRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x425670 (thiscall, no arguments; ret 0): virtual slot 28 */
int CFarmBuildingRole::ReturnConstSlot28()
{
    return FARM_SLOT28_VALUE;
}

}
}
}

/* the hook entries (thiscall; a forwarding call ends with its own ret, the barrier keeps the compiler from a jmp) */

/* 0x42FCE0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
   the base load; the unwind action is IBuildingRole::SetVtableOnly (0x41D840). Then the vtable 0x5C4CA4, the version (must be 1)
   and the word objectId. */
game::roles::buildings::CFarmBuildingRole *game::roles::buildings::CFarmBuildingRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);
    msvc6::UnwindGuard onThrow([this] { IBuildingRole::SetVtableOnly(); });
    *reinterpret_cast<uintptr_t *>(this) = EXE_ADDRESS(0x005C4CA4u);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (&objectId);
    onThrow.Dismiss();
    return this;
}

game::roles::buildings::CFarmBuildingRole *CC_THISCALL S4R_CFarmBuildingRole_ConstructForLoad(game::roles::buildings::CFarmBuildingRole *self, void *stream)
{
    game::roles::buildings::CFarmBuildingRole *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_CFarmBuildingRole_Dump(game::roles::buildings::CFarmBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::IBuildingRole *S4R_CFarmBuildingRole_ScalarDeleting(game::roles::buildings::CFarmBuildingRole *self, unsigned flags)
{
    game::roles::IBuildingRole *r = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CFarmBuildingRole_DestructorBody(game::roles::buildings::CFarmBuildingRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CFarmBuildingRole_TypeId(game::roles::buildings::CFarmBuildingRole *self)
{
    int r = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL uint8_t S4R_CFarmBuildingRole_ReturnTrueSlot10(game::roles::buildings::CFarmBuildingRole *self)
{
    bool r = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL uint8_t S4R_CFarmBuildingRole_ReturnTrueSlot11(game::roles::buildings::CFarmBuildingRole *self)
{
    bool r = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL int S4R_CFarmBuildingRole_ReturnZeroSlot13(game::roles::buildings::CFarmBuildingRole *self, int unused)
{
    int r = self->ReturnZeroSlot13(unused);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL unsigned S4R_CFarmBuildingRole_ObjectId(game::roles::buildings::CFarmBuildingRole *self, int unused)
{
    unsigned r = self->ObjectId(unused);
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CFarmBuildingRole_StepAndDraw(game::roles::buildings::CFarmBuildingRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CFarmBuildingRole_NoOpSlot17(game::roles::buildings::CFarmBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CFarmBuildingRole_NoOpSlot23(game::roles::buildings::CFarmBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CFarmBuildingRole_SetObjectFlag10(game::roles::buildings::CFarmBuildingRole *self, int unused, uint8_t set)
{
    self->SetObjectFlag10(unused, set);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CFarmBuildingRole_ReturnConstSlot28(game::roles::buildings::CFarmBuildingRole *self)
{
    int r = self->ReturnConstSlot28();
    S4R_NO_TAIL_JUMP();
    return r;
}

CC_THISCALL void S4R_CFarmBuildingRole_SelectFootprint(game::roles::buildings::CFarmBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->SelectFootprint(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CFarmBuildingRole_Slot6(game::roles::buildings::CFarmBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CFarmBuildingRole_Slot19(game::roles::buildings::CFarmBuildingRole *self, game::simulation::ObjectBase *obj, int id)
{
    bool r = self->Slot19(obj, id);
    S4R_NO_TAIL_JUMP();
    return r ? 1 : 0;
}

CC_THISCALL void S4R_CFarmBuildingRole_Slot22(game::roles::buildings::CFarmBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag)
{
    self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CFarmBuildingRole_Step(game::roles::buildings::CFarmBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Step(obj);
    S4R_NO_TAIL_JUMP();
}

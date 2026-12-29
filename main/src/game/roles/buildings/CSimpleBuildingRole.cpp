/* CSimpleBuildingRole.cpp - CSimpleBuildingRole (CSimpleBuildingRole.hpp): 0x4255F0 (Destruct), 0x4255D0 (slot 2), 0x438990 (slot 1),
   0x425590 (slot 0), 0x425580 (slot 28), 0x4255A0 (slot 10), 0x4255B0 (slot 11), 0x425550 (slot 13), 0x425560 (slot 14),
   0x425570 (slot 17), 0x4255C0 (slot 23).
   0x4389F0 (slot 7, the type setter with the 0x72E154 kind table).
   0x439140 (slot 22).
   0x438BF0 (slot 3, Step).
   Not rebuilt yet (original code): the stream constructor (0x438920).
   Also rebuilt: slot 19 (0x438B00). */
#include "game/RingStepTable.hpp"
#include "game/info/CResourceCollectorInfo.hpp"
#include "game/roles/buildings/BuildingFootprintTable.hpp"
#include "game/roles/SettlerTypeEntry.hpp"
#include "game/movement/WalkTables.hpp"
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "msvc6.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/buildings/CSimpleBuildingRole.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "msvc6_stream.h"
#include "game/simulation/CObjectList.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "engine/IEventEngine.hpp"
#include "resources/CGfxManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/EntityConstants.hpp"
#include "game/map/MapPosition.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/objects/CSettler.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/info/CBuildingInfoEx.hpp"

using game::BuildingKind;

using game::simulation::ObjectFlags;

/* game globals and the vtable of the base */

namespace game {
namespace roles {
namespace buildings {

/* 0x4390B0 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the
   object; the building image (0x586370, the job counters at +0x4C); the group record's byte (the table 0x7D19C4, 48 bytes per
   group, the byte at out+0x2CB); the base's 0x429930 (the out block and the group); then, when byte +0x1D is 1 and the
   object's word +0x0C is 0x1B, the object-image record (0x4544B0) of the target object at out+0xC8. The out block's layout
   is not named yet. */
void game::roles::buildings::CSimpleBuildingRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    const uint32_t player = building.Player();
    StorePlayerColour(record, player);
    StoreBaseImages(record, player);
    if (building.buildingKind == BuildingKind::Healerhut)
        StoreTargetImage(record.targets[0]);
}

/* 0x438A70 (thiscall, one argument: the object; ret 4): virtual slot 6, the start. The base step (0x42A160) on the object;
   the role's byte +0x17C and byte +0x1C are cleared and active is set to 1; the type setter (SetType) fills the entry and the
   dword at +0x20 from the building; 0x470C70 runs with 2; then, when the object's flag 0x200 is set, the virtual slot 22 runs
   with (the object, 0). */
void CSimpleBuildingRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);                                      /* 0x42A160 */
    searchCooldown = 0;
    searchWrapPending = 0;
    active = 1;
    SetType(obj);
    obj->RegisterForLogicUpdate(2);
    if (obj->HasFlag(ObjectFlags::Selected)) {
        void **vt = *reinterpret_cast<void ***>(this);
        ((void (CC_THISCALL *)(void *, void *, int))vt[22])(this, obj, 0);
    }
}

namespace {

/* the record tables of the building types, indexed by (type, race) as 11 * (type + 70 * race): the table at 0x72E154 holds dword
   pointers to the records (their bytes +0x0D and +0x0E are the cell offsets of the record); the 4-byte entries at 0x72E148 + 4 * index
   (the byte +2 is a threshold, the byte +6 the first argument of 0x40EE20). The team of a player is the dword at 0x8076DC + 4 * player. */
inline uint32_t SimpleRecordIndex(uint32_t type, uint32_t race)
{
    return type + 70u * race;
}

inline const uint8_t *SimpleRecordOf(uint32_t index)
{
    return game::roles::SettlerTypeEntry::At(index).Record();
}

inline const uint8_t *SimpleEntryOf(uint32_t index)
{
    return reinterpret_cast<const uint8_t *>(&game::roles::SettlerTypeEntry::At(index));
}

inline uint32_t SimpleTeamOf(uint32_t player)
{
    return static_cast<uint32_t>(game::CPlayerManager::Team(static_cast<int>(player)));
}

}

namespace {

/* the word table at 0x66E5BE (four bytes per entry, indexed by the count at the type entry's +0x1EC): the wrap limit of the cursor */
inline const uint16_t &SearchLimitWord(uint32_t index)
{
    return *reinterpret_cast<const uint16_t *>(static_cast<uintptr_t>(::game::RingStepTable::Bytes(0x06u) + 4u * index));
}

}

/* 0x438BF0 (thiscall, one argument: the object; ret 4): virtual slot 3, the state machine. The original's EH frame (fs:[0], scope
   table 0x5B2E18, no catch block) only unwinds: its state writes are not reproduced, and the locals it covers are plain structs.
   Selected objects get slot 22 with the flag 1 first. The states (the role's byte +0x04):
   1: slot 30 (AcquireTarget); true makes the state 3, false registers the object with 0x1F.
   2: byte +0x05 is compared (unsigned) with the entry's byte +0x1E0: above it, +0x05 = 0, the state 3 and RegisterForLogicUpdate(1);
      else +0x05 is incremented and RegisterForLogicUpdate(0x0E).
   3: needs byte +0x1D and the object's Working flag, else 0x1F. Then by the object's type:
      2: slot 26 (obj, 1) (false gives 0x1F). The pile of targetId (+0x08) gets its position = the building's point48, the id of
         the pile goes to the id table (0x681E08) at the footprint cell of the building (CBuilding::FootprintCellIndex), the pile
         loses Visible and Held, and its slot 20 gets {6, 0, 0, the 0x40EE20 result, candidatePosition}. The 0x40EE20 / 0x40EB20 helpers
         (on 0x682A38) give the result from the pile's record: 0 gives 0x0E; else 0x40EB20 is called with (cellX, cellY, result, 0).
      0x1B: the id table at the building's CellOfPoint4C gives an id; when it is nonzero and KindOneIdOrZero gives a settler, the
         settler gets its slot 20 event {3, 0, the byte at the entry's pointer +0x2C4, the settler's id}, with the team and flag
         checks, when its slot 10 is below the entry's byte +2, and +0x17C = 0. Otherwise (and when the settler has no match):
         +0x17C is decremented when nonzero (then 0x1F); else the 30 neighbour cells starting at word +0x14 are searched (see the
         code). A found settler gets {0x11, 0x0D, 0, the building's point4C, 0} on its slot 20, +0x17C = 10 and 0x0E.
      any other type: 0x1F. */
void game::roles::buildings::CSimpleBuildingRole::Step(game::simulation::ObjectBase *obj)
{
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 1);

    switch (active) {
    case 1:
        if (AcquireTarget(static_cast<game::simulation::CBuilding *>(obj)))
            active = 3;
        else
            obj->RegisterForLogicUpdate(0x1F);
        return;
    case 2: {
        const uint8_t limit = reinterpret_cast<const uint8_t *>(typeEntry)[0x1E0];
        if (flag05 > limit) {
            flag05 = 0;
            active = 3;
            obj->RegisterForLogicUpdate(1);
        } else {
            flag05 = static_cast<uint8_t>(flag05 + 1);
            obj->RegisterForLogicUpdate(0x0E);
        }
        return;
    }
    case 3:
        break;
    default:
        return;
    }

    if (hasTarget == 0 || !obj->HasFlag(ObjectFlags::Working)) {
        obj->RegisterForLogicUpdate(0x1F);
        return;
    }

    if (obj->type == 2) {
        if (!SearchCandidate(static_cast<game::simulation::CBuilding *>(obj), 1)) {
            obj->RegisterForLogicUpdate(0x1F);
            return;
        }
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[targetId];
        const uint32_t race = static_cast<uint32_t>(pile->Race());
        const uint32_t pileIndex = SimpleRecordIndex(pile->type, race);
        const uint8_t *record = SimpleRecordOf(pileIndex);
        const int32_t offX = static_cast<int8_t>(record[0x0D]);
        const int32_t offY = static_cast<int8_t>(record[0x0E]);
        const uint32_t slotByte6 = SimpleEntryOf(pileIndex)[6];
        const int32_t cellY = (candidatePosition >> 16) - offY;
        const int32_t cellX = static_cast<int32_t>(candidatePosition & 0xFFFF) - offX;
        const int32_t cellWidth = game::map::Landscape::Get().Size();
        const uint8_t *cells = game::map::Landscape::Get().Bytes();
        const uint8_t cellByte = cells[(cellWidth * cellY + cellX) * 4 + 1];
        const uint32_t helper = game::simulation::CDecoObjects::ChooseCode(slotByte6, race, cellByte);
        if (helper == 0) {
            obj->RegisterForLogicUpdate(0x0E);
            return;
        }
        game::simulation::CDecoObjects::Instance().MarkKindCells(cellX, cellY, helper, 0u);

        auto *building = static_cast<game::simulation::CBuilding *>(obj);
        pile->pos = game::map::MapPosition(building->point48);
        const uint32_t footprintCell = building->FootprintCellIndex();
        game::map::Landscape::Get().CellWords()[footprintCell] = targetId;
        pile->RemoveFlag(ObjectFlags::Visible | ObjectFlags::Held);
        game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 6, 0, 0, static_cast<int>(helper), candidatePosition};
        game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
        target->CallPostEvent(&event);
        return;
    }

    if (obj->type != 0x1B) {
        obj->RegisterForLogicUpdate(0x1F);
        return;
    }

    /* the building's cell (CellOfPoint4C) gives an id; the settler of that id, when its team, flags, slot 10 and the entry pass */
    auto *building = static_cast<game::simulation::CBuilding *>(obj);
    const uint32_t cellId = game::map::Landscape::Get().CellWords()[building->CellOfPoint4C()];
    const uint32_t candidateId = cellId != 0 ? game::simulation::CObjectList::KindOneIdOrZero(cellId) : 0u;
    if (candidateId != 0) {
        game::simulation::ObjectBase *candidate = game::simulation::CObjectList::Instance()[candidateId];
        const uint8_t *candidateEntry = SimpleEntryOf(SimpleRecordIndex(candidate->type, static_cast<uint32_t>(candidate->Race())));
        if (SimpleTeamOf(candidate->Player()) == SimpleTeamOf(obj->Player()) && candidate->FlagClass() != game::simulation::ObjectClass::Civilian) {
            const int32_t slot10 = reinterpret_cast<int32_t (CC_THISCALL *)(void *)>(VFUNC(candidate, 10))(candidate);
            if (slot10 < static_cast<int32_t>(candidateEntry[2])) {
                const uint8_t *table2c4 = *reinterpret_cast<const uint8_t *const *>(static_cast<const uint8_t *>(typeEntry) + 0x2C4);
                searchCooldown = 0;
                game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 3, 0, 0, *table2c4, static_cast<int>(candidateId)};
                game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
                target->CallPostEvent(&event);
                return;
            }
        }
    }

    if (searchCooldown != 0) {
        searchCooldown = static_cast<uint8_t>(searchCooldown - 1);
        obj->RegisterForLogicUpdate(0x1F);
        return;
    }

    /* the search of the 30 neighbour cells (the offsets are the byte pairs at 0x66E6EC, from the word +0x14) around the building's
       point50 (x low word, y high word, signed) */
    const int32_t x0 = static_cast<int32_t>(static_cast<uint32_t>(building->point50) & 0xFFFFu);
    const int32_t y0 = building->point50 >> 16;
    const int32_t width = game::map::Landscape::Get().Size();
    const int8_t *offsets = game::movement::WalkTables::Spiral();
    int32_t steps = 30;
    bool found = false;
    for (int32_t i = 0; i < 30; ++i) {
        const uint32_t k = static_cast<uint32_t>(searchCursor0) + static_cast<uint32_t>(i);
        const int32_t x = x0 + offsets[4 * k];
        const int32_t y = y0 + offsets[4 * k + 1];
        if (static_cast<uint32_t>(x) >= static_cast<uint32_t>(width) || static_cast<uint32_t>(y) >= static_cast<uint32_t>(width))
            continue;
        const uint32_t id = game::map::Landscape::Get().CellWords()[width * y + x];
        if (id == 0)
            continue;
        const uint32_t settlerId = game::simulation::CObjectList::KindOneIdOrZero(id);
        if (settlerId == 0)
            continue;
        game::simulation::ObjectBase *settler = game::simulation::CObjectList::Instance()[settlerId];
        const uint8_t *settlerEntry = SimpleEntryOf(SimpleRecordIndex(settler->type, static_cast<uint32_t>(settler->Race())));
        if (settler->FlagClass() == game::simulation::ObjectClass::Civilian)
            continue;
        if (SimpleTeamOf(settler->Player()) != SimpleTeamOf(obj->Player()))
            continue;
        const int32_t slot10 = reinterpret_cast<int32_t (CC_THISCALL *)(void *)>(VFUNC(settler, 10))(settler);
        if (slot10 >= static_cast<int32_t>(settlerEntry[2]))
            continue;
        /* the settler's role (the settler's pointer at +0x64) and its state byte (+0x04) */
        const uint8_t roleState = static_cast<uint8_t>(static_cast<game::simulation::CSettler *>(settler)->role->state);
        if (roleState != 0x1B && roleState != 0x11)
            continue;
        game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 0x11, 0x0D, 0, building->point4C, 0};
        settler->CallPostEvent(&event);
        steps = i + 1;
        found = true;
        break;
    }

    /* the word +0x14 moves on by the steps; at or above the entry's limit (the word table at 0x66E5BE, by the count at +0x1EC) it wraps */
    searchCursor0 = static_cast<uint16_t>(searchCursor0 + steps);
    const uint32_t count = *reinterpret_cast<const uint32_t *>(static_cast<const uint8_t *>(typeEntry) + 0x1EC);
    const uint16_t limit = SearchLimitWord(count);
    if (searchCursor0 >= limit)
        searchCursor0 = 0;

    if (found) {
        searchCooldown = 10;
        obj->RegisterForLogicUpdate(0x0E);
        return;
    }
    obj->RegisterForLogicUpdate(0x1F);
}

/* 0x4255F0 (thiscall, no arguments; ret 0): the destructor body, stores the IBuildingRole vptr */
void CSimpleBuildingRole::Destruct()
{
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x4255D0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CSimpleBuildingRole *CSimpleBuildingRole::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x438990 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump, then the constant 1 and the
   byte at +0x17C as an int, written as " 1 " then " " byte " " (the same pattern as the gather role's dump) */
void CSimpleBuildingRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    stream << (char)(' ');
    stream << (unsigned)(1);
    stream << (char)(' ');
    stream << (char)(' ');
    stream << (int)(searchCooldown);
    stream << (char)(' ');
}

/* 0x425590 (thiscall, no arguments; ret 0): virtual slot 0 */
int CSimpleBuildingRole::TypeId()
{
    return CSimpleBuildingRole::GlobalTypeId();
}

/* 0x425580 (thiscall, no arguments; ret 0): virtual slot 28 */
int CSimpleBuildingRole::ReturnOneSlot28()
{
    return 1;
}

/* 0x4255A0 (thiscall, no arguments; ret 0): virtual slot 10 */
bool CSimpleBuildingRole::ReturnTrueSlot10()
{
    return true;
}

/* 0x4255B0 (thiscall, no arguments; ret 0): virtual slot 11 */
bool CSimpleBuildingRole::ReturnTrueSlot11()
{
    return true;
}

/* 0x425550 (thiscall, one argument, unused; ret 4): virtual slot 13 */
uint32_t CSimpleBuildingRole::ReturnZeroSlot13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425560 (thiscall, one argument, unused; ret 4): virtual slot 14 */
uint32_t CSimpleBuildingRole::ReturnZeroSlot14(int unused)
{
    (void)unused;
    return 0;
}

/* 0x425570 (thiscall, one argument, unused; ret 4): virtual slot 17 */
void CSimpleBuildingRole::NoOpSlot17(int unused)
{
    (void)unused;
}

/* 0x4255C0 (thiscall, two arguments; ret 8): virtual slot 23 */
void CSimpleBuildingRole::NoOpSlot23(int a, int b)
{
    (void)a;
    (void)b;
}

/* 0x4389F0 (thiscall, one argument: the building object; ret 4): virtual slot 7, the type setter (see the header) */
void CSimpleBuildingRole::SetType(game::simulation::ObjectBase *building)
{
    const game::RaceKind a = building->Race();
    uint32_t e = 83 * static_cast<unsigned>(a) + building->type;
    typeEntry = game::roles::buildings::BuildingFootprintTable::Records() + 848 * e;
    if (building->buildingKind == BuildingKind::Healerhut) {
        candidateCallback = 0;
        return;
    }
    int32_t kind = static_cast<int8_t>(reinterpret_cast<uint8_t *>(typeEntry)[0x1DE]);
    const uint32_t idx = static_cast<uint32_t>(kind + 70 * static_cast<int32_t>(a));
    const uint32_t *record = reinterpret_cast<const uint32_t *>(game::roles::SettlerTypeEntry::At(idx).Record());
    candidateCallback = record[2];
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL void S4R_CSimpleBuildingRole_Destruct(game::roles::buildings::CSimpleBuildingRole *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CSimpleBuildingRole *S4R_CSimpleBuildingRole_ScalarDeleting(game::roles::buildings::CSimpleBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x438900 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
   the base load; the unwind action is IBuildingRole::SetVtableOnly (0x41D840). Then the vtable 0x5C4EB4, the version (must be 1)
   and searchCooldown, which the original reads as a short and keeps the low byte of. */
game::roles::buildings::CSimpleBuildingRole *game::roles::buildings::CSimpleBuildingRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);
    msvc6::UnwindGuard onThrow([this] { IBuildingRole::SetVtableOnly(); });
    *reinterpret_cast<uintptr_t *>(this) = 0x005C4EB4u;

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    short raw = 0;
    stream >> (&raw);
    searchCooldown = static_cast<uint8_t>(raw);
    onThrow.Dismiss();
    return this;
}

game::roles::buildings::CSimpleBuildingRole *CC_THISCALL S4R_CSimpleBuildingRole_ConstructForLoad(game::roles::buildings::CSimpleBuildingRole *self, void *stream)
{
    game::roles::buildings::CSimpleBuildingRole *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_CSimpleBuildingRole_Dump(game::roles::buildings::CSimpleBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CSimpleBuildingRole_TypeId(game::roles::buildings::CSimpleBuildingRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSimpleBuildingRole_ReturnOneSlot28(game::roles::buildings::CSimpleBuildingRole *self)
{
    auto result = self->ReturnOneSlot28();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CSimpleBuildingRole_ReturnTrueSlot10(game::roles::buildings::CSimpleBuildingRole *self)
{
    auto result = self->ReturnTrueSlot10();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CSimpleBuildingRole_ReturnTrueSlot11(game::roles::buildings::CSimpleBuildingRole *self)
{
    auto result = self->ReturnTrueSlot11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CSimpleBuildingRole_ReturnZeroSlot13(game::roles::buildings::CSimpleBuildingRole *self, int unused)
{
    auto result = self->ReturnZeroSlot13(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CSimpleBuildingRole_ReturnZeroSlot14(game::roles::buildings::CSimpleBuildingRole *self, int unused)
{
    auto result = self->ReturnZeroSlot14(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSimpleBuildingRole_StepAndDraw(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSimpleBuildingRole_Slot6(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSimpleBuildingRole_Step(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Step(obj);
    S4R_NO_TAIL_JUMP();
}

namespace {

/* the message record of slot 22: the two copies are at 0x794648 (building type 0x1B, kind 0) and 0x793F20 (other types, kind 2).
   Field names are guesses from the use. The fields +0x14 and +0x15 are written only by the second copy. */
struct SimpleMessageRecord {
    const void *vtbl;       /* +0x00: not written here */
    uint32_t    kind;       /* +0x04: 0 or 2 */
    uint8_t     type;       /* +0x08: the low byte of the object's type word */
    uint8_t     race;       /* +0x09: the low nibble of the object's playerAndRace */
    uint8_t     active;     /* +0x0A: the role's byte +0x1D */
    uint8_t     one;        /* +0x0B: 1 */
    uint8_t     flagBit;    /* +0x0C: bit 0x1000 of the object's flags, as 0 or 1 */
    uint8_t     flagD;      /* +0x0D: 1 when the type entry's signed dword +0x1EC is above 0, else 0 */
    uint8_t     pad0E;      /* +0x0E: not written here */
    uint8_t     countNone;  /* +0x0F: CountOf(player, type, 0) */
    uint8_t     countBuilt; /* +0x10: CountOf(player, type, 1) */
    uint8_t     entryByte;  /* +0x11: the type entry's byte +0x1DE, written when the role's byte +0x1D is set */
    uint8_t     pad12;      /* +0x12 */
    uint8_t     pad13;      /* +0x13 */
    uint8_t     pad14;      /* +0x14: zeroed by the second copy only */
    uint8_t     pad15;      /* +0x15: zeroed by the second copy only */
};
static_assert(offsetof(SimpleMessageRecord, entryByte) == 0x11, "entryByte");
static_assert(offsetof(SimpleMessageRecord, pad15) == 0x15, "pad15");

/* the copy of the record at 0x793F20 (the other building types, kind 2) */
inline SimpleMessageRecord &OtherTypeMessageRecord() { return *reinterpret_cast<SimpleMessageRecord *>(reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::s_instance)); }

}

/* 0x439140 (thiscall, two arguments: the object and the flag byte; ret 8): virtual slot 22. Fills one of two message records and
   sends a CEvn_Event with the type 0x25C (flag not 0) or 0x25A (flag 0). When the object's word +0x0C is 0x1B the record at 0x794648
   is used (kind 0, its byte +0x0D set only from the type entry), otherwise the record at 0x793F20 (kind 2, +0x14 and +0x15 zeroed).
   The original's EH frame only runs the event's destructor while unwinding (no catch block), and it is not reproduced here.
   The engine is not checked for null before the send, as in the original. */
void game::roles::buildings::CSimpleBuildingRole::Slot22(game::simulation::ObjectBase *obj, uint8_t flag)
{
    const bool typeIs1B = obj->type == 0x1B;
    SimpleMessageRecord &rec = typeIs1B ? *reinterpret_cast<SimpleMessageRecord *>(&game::info::CBuildingInfoEx::Instance())
                                        : OtherTypeMessageRecord();
    rec.kind = typeIs1B ? 0u : 2u;
    rec.type = static_cast<uint8_t>(obj->type);
    rec.race = static_cast<uint8_t>(obj->Race());
    rec.active = hasTarget;
    rec.one = 1;
    rec.flagBit = obj->HasFlag(ObjectFlags::Working) ? 1 : 0;
    rec.flagD = 0;
    if (*reinterpret_cast<const int32_t *>(static_cast<const uint8_t *>(typeEntry) + 0x1EC) > 0)
        rec.flagD = 1;
    const int player = static_cast<int>(obj->Player());
    rec.countNone = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 0));
    rec.countBuilt = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 1));
    if (hasTarget != 0)
        rec.entryByte = static_cast<const uint8_t *>(typeEntry)[0x1DE];
    if (!typeIs1B) {
        rec.pad14 = 0;
        rec.pad15 = 0;
    }

    const unsigned type = flag != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::CEvn_Event ev(type, 0, typeIs1B ? static_cast<unsigned>(reinterpret_cast<uintptr_t>(&game::info::CBuildingInfoEx::Instance()))
                                            : reinterpret_cast<uintptr_t>(&::game::info::CResourceCollectorInfo::s_instance));
    engine::IEventEngine::Current()->SendAMessage(ev);
}

CC_THISCALL void S4R_CSimpleBuildingRole_Slot22(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag)
{
    self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSimpleBuildingRole_NoOpSlot17(game::roles::buildings::CSimpleBuildingRole *self, int unused)
{
    self->NoOpSlot17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSimpleBuildingRole_NoOpSlot23(game::roles::buildings::CSimpleBuildingRole *self, int a, int b)
{
    self->NoOpSlot23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSimpleBuildingRole_SetType(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *building)
{
    self->SetType(building);
    S4R_NO_TAIL_JUMP();
}

/* 0x438B00 (thiscall, two arguments: the building and the settler's id; ret 8; al = 1): virtual slot 19. Only a building of
   the type 0x1B gets a walk target, and only there the settler gets the flag Hidden. */
bool game::roles::buildings::CSimpleBuildingRole::Slot19(game::simulation::ObjectBase *obj, uint32_t id)
{
    game::simulation::CSettler &settler = *static_cast<game::simulation::CSettler *>(game::simulation::CObjectList::Instance()[id]);
    if (hasTarget == 0) {
        hasTarget = 1;
        targetId = static_cast<uint16_t>(id);
    }
    if (obj->type == 0x1B) {
        SetWalkTargetFromFootprint(settler, *static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[ownerId]));
        settler.AddFlag(game::simulation::ObjectFlags::Hidden);
    }
    settler.action = game::EntityAction::InPlace;
    settler.RemoveFlag(game::simulation::ObjectFlags::Visible);
    if (reinterpret_cast<const uint8_t *>(typeEntry)[0x1E0] != 0) {
        flag05 = 0;
        obj->RegisterForLogicUpdate(0x0E);
    } else {
        obj->RegisterForLogicUpdate(0x1F);
    }
    active = 2;
    /* the virtual slot 18 of this role, with (the building, 0) */
    CallSlot18(obj, 0);
    return true;
}

/* 0x438B00 (thiscall, two arguments; ret 8): the thunk of CSimpleBuildingRole::Slot19 (virtual slot 19) */
uint8_t CC_THISCALL S4R_CSimpleBuildingRole_Slot19(game::roles::buildings::CSimpleBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id)
{
    uint8_t r = self->Slot19(obj, id) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
}

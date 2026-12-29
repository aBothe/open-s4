/* CSmallTempleRole.cpp - CSmallTempleRole (CSmallTempleRole.hpp): 0x4257E0 (TypeId), 0x4257D0 (Kind), 0x4394D0 (Dump),
   0x425820 (ScalarDeleting), 0x439550 (SetEntry), 0x439C40 (SetFlag10), 0x4257F0, 0x425800, 0x4257A0, 0x4257B0,
   0x4257C0, 0x425810 (the constant, the field and the empty slots), 0x439970 (StepAndDraw) and 0x439590 (Slot6).
   0x439810 (slot 3) and 0x439AB0 (slot 22).
   0x4396B0 (slot 19, the x87 placement in inline asm). Not rebuilt: the stream constructor 0x439440.
   The EH frame of 0x4396B0 (handler 0x5B2E78) is not reproduced: it only cleans up the local event record while unwinding
   (the normal path just resets the record's vptr, which is done). */
#include "game/info/CSmallTempleInfo.hpp"
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "msvc6_stream.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/buildings/CSmallTempleRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/statistics/CStatistic.hpp"
#include "engine/IEventEngine.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/RoleConstants.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and the original functions still called (their stack cleanup as in the disassembly) */
#define SMALLTEMPLE_KIND       0x10                         /* the small temple's kind number (slot 28) */


#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/objects/CPile.hpp"
#include "game/map/Landscape.hpp"

/* the dump (the MSVC6 operator<< overloads, the IAT addresses as in IBuildingRole.cpp) */

namespace game {
namespace roles {
namespace buildings {

namespace {

/* the building-type entry of an object: index Y = 83 * kind + word0C (kind = the byte at +0x20 and 0xF), entry = table + 848 * Y */
uint8_t *SmallTempleEntryFor(game::simulation::ObjectBase *obj)
{
    const game::RaceKind kind = obj->Race();
    unsigned y = 83 * static_cast<unsigned>(kind) + obj->type;
    return BuildingTypeEntry(y);
}

}

/* 0x4257E0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CSmallTempleRole::TypeId()
{
    return CSmallTempleRole::GlobalTypeId();
}

/* 0x4257D0 (thiscall, no arguments; ret 0): virtual slot 28 */
int CSmallTempleRole::Kind()
{
    return SMALLTEMPLE_KIND;
}

/* 0x4394D0 (thiscall, one argument: the stream; ret 4): virtual slot 1. The base dump, then " 1 " (the constant 1), " <word> "
   (the word at +0x17C) and " <dword> " (the dword at +0x180). */
void CSmallTempleRole::Dump(msvc6::OStream &stream)
{
    IBuildingRole::Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (uint16_t)(servedPileId) << (char)(' ');
    s << (char)(' ') << (unsigned)(dword180) << (char)(' ');
}

/* 0x425820 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
IBuildingRole *CSmallTempleRole::ScalarDeleting(unsigned flags)
{
    IBuildingRole *self = this;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return self;
}

/* 0x439550 (thiscall, one argument: the object; ret 4): virtual slot 7 */
void CSmallTempleRole::SetEntry(game::simulation::ObjectBase *obj)
{
    entry = SmallTempleEntryFor(obj);
}

/* 0x439C40 (thiscall, two arguments: an unused value and the flag; ret 8): virtual slot 18. The flag 0x10 of the object at
   the id servedPileId is set when the flag is nonzero, cleared otherwise. */
void CSmallTempleRole::SetFlag10(int unused, bool on)
{
    (void)unused;
    game::simulation::ObjectBase *target = CObjectList::Instance()[servedPileId];
    if (on)
        target->AddFlag(ObjectFlags::Marked);
    else
        target->RemoveFlag(ObjectFlags::Marked);
}

/* 0x4257F0 (thiscall, no arguments; ret 0; returns true): virtual slot 10 */
bool CSmallTempleRole::ReturnTrue()
{
    return true;
}

/* 0x425800 (thiscall, no arguments; ret 0; returns true): virtual slot 11 */
bool CSmallTempleRole::ReturnTrue11()
{
    return true;
}

/* 0x4257A0 (thiscall, one argument; ret 4; returns 0): virtual slot 13 */
int CSmallTempleRole::ReturnZero13(int unused)
{
    (void)unused;
    return 0;
}

/* 0x4257B0 (thiscall, one argument; ret 4): virtual slot 14, returns the word at +0x17C */
int CSmallTempleRole::Word17C(int unused)
{
    (void)unused;
    return servedPileId;
}

/* 0x4257C0 (thiscall, one argument; ret 4): virtual slot 17, empty */
void CSmallTempleRole::NoOp17(int unused)
{
    (void)unused;
}

/* 0x425810 (thiscall, two arguments; ret 8): virtual slot 23, empty */
void CSmallTempleRole::NoOp23(int a, int b)
{
    (void)a;
    (void)b;
}

namespace {

/* a dword of a building type record at any alignment */
uint32_t ReadDwordAt(const uint8_t *p)
{
    uint32_t v;
    __builtin_memcpy(&v, p, 4);
    return v;
}

}

/* 0x439970 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5 (see the header) */
void game::roles::buildings::CSmallTempleRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    const uint32_t player = building.Player();
    StorePlayerColour(record, player);
    StoreLevelImage(record);
    StoreBaseImages(record, player);
    StoreTargetImage(record.targets[0]);
    game::simulation::DrawRecord::PileImage *next = record.piles;
    AddObjectRecord(servedPileId, next);
}

/* 0x439590 (thiscall, one argument: the object; ret 4): virtual slot 6 (see the header) */
void CSmallTempleRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);                            /* 0x42A160 */
    dword180 = 0;
    active = 1;
    servedPileId = 0;
    const int width = game::map::Landscape::Get().Size();
    const int count = static_cast<int8_t>(entry[0x39]);
    for (int i = 0; i < count; ++i) {
        const uint8_t *row = entry + 0x10 * i;          /* the record i of the entry's table */
        /* the cell of the object: the remainder is x, the quotient is y (the original takes both from one idiv each) */
        const int cell = static_cast<int32_t>(obj->CellIndex());
        const int x = cell % width;
        const int y = cell / width;
        /* 0x41B1D0: CPileManager::Create (x, y, kind, 0, role, byte 4A, byte 49, word 4C, word 4E); the kind, byte 4A and byte
           49 are read as bytes, the role as a sign-extended byte, the two words as the low words of the dwords +0x44 and +0x48 */
        const uint32_t pile = static_cast<uint32_t>(game::simulation::CPileManager::Instance()->Create(
            x + static_cast<int8_t>(row[0x3c]), y + static_cast<int8_t>(row[0x3d]),
            row[0x3e], 0, static_cast<unsigned>(static_cast<int8_t>(row[0x3f])),
            row[0x40], row[0x41],
            static_cast<uint16_t>(ReadDwordAt(row + 0x44)), static_cast<uint16_t>(ReadDwordAt(row + 0x48))));
        GivePileToOwner(CObjectList::Instance()[pile], obj->id);   /* 0x41A400 */
        if (row[0x41] == 1) {
            game::simulation::ObjectBase *created = CObjectList::Instance()[pile];
            created->RemoveFlag(ObjectFlags::Visible);
        }
        if (static_cast<int8_t>(row[0x3f]) == 1)
            servedPileId = static_cast<uint16_t>(pile);
    }
    /* virtual slot 30 on this (the object as the argument, 0x429520 for this class: its answer is not used) */
    AcquireTarget(static_cast<game::simulation::CBuilding *>(obj));
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 0);
}

}
}
}

/* the hook entries (thiscall, the stack cleanup of each original) */
CC_THISCALL int S4R_CSmallTempleRole_TypeId(game::roles::buildings::CSmallTempleRole *self)
{
    int result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSmallTempleRole_Kind(game::roles::buildings::CSmallTempleRole *self)
{
    int result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x439430 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
   the base load; the unwind action is IBuildingRole::SetVtableOnly (0x41D840). Then the vtable 0x5C4A10, the version (must be 1),
   the word servedPileId and the dword dword180. */
game::roles::buildings::CSmallTempleRole *game::roles::buildings::CSmallTempleRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);
    msvc6::UnwindGuard onThrow([this] { IBuildingRole::SetVtableOnly(); });
    *reinterpret_cast<uintptr_t *>(this) = 0x005C4A10u;

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (&servedPileId);
    stream >> (&dword180);
    onThrow.Dismiss();
    return this;
}

game::roles::buildings::CSmallTempleRole *CC_THISCALL S4R_CSmallTempleRole_ConstructForLoad(game::roles::buildings::CSmallTempleRole *self, void *stream)
{
    game::roles::buildings::CSmallTempleRole *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_CSmallTempleRole_Dump(game::roles::buildings::CSmallTempleRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::IBuildingRole *S4R_CSmallTempleRole_ScalarDeleting(game::roles::buildings::CSmallTempleRole *self, unsigned flags)
{
    game::roles::IBuildingRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSmallTempleRole_SetEntry(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->SetEntry(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSmallTempleRole_SetFlag10(game::roles::buildings::CSmallTempleRole *self, int unused, uint8_t on)
{
    self->SetFlag10(unused, on != 0);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CSmallTempleRole_ReturnTrue(game::roles::buildings::CSmallTempleRole *self)
{
    bool result = self->ReturnTrue();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CSmallTempleRole_ReturnTrue11(game::roles::buildings::CSmallTempleRole *self)
{
    bool result = self->ReturnTrue11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSmallTempleRole_ReturnZero13(game::roles::buildings::CSmallTempleRole *self, int unused)
{
    int result = self->ReturnZero13(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSmallTempleRole_Word17C(game::roles::buildings::CSmallTempleRole *self, int unused)
{
    int result = self->Word17C(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSmallTempleRole_NoOp17(game::roles::buildings::CSmallTempleRole *self, int unused)
{
    self->NoOp17(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSmallTempleRole_NoOp23(game::roles::buildings::CSmallTempleRole *self, int a, int b)
{
    self->NoOp23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSmallTempleRole_StepAndDraw(game::roles::buildings::CSmallTempleRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSmallTempleRole_Slot6(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

namespace {

/* the message record of slot 22 at 0x7944A8 (kind 8). Field names are guesses from the use. */
struct TempleMessageRecord {
    const void *vtbl;       /* +0x00: not written here */
    uint32_t    kind;       /* +0x04: 8 */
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
    uint8_t     slot15Value; /* +0x14: the slot 15 value of the object of word +0x17C */
    uint8_t     slot10Value; /* +0x15: the slot 10 value of the object of word +0x17C */
    uint8_t     pad16;      /* +0x16 */
    uint8_t     pad17;      /* +0x17 */
    uint32_t    statValue;  /* +0x18: S4R_PlayerMana of the object's player */
};
static_assert(offsetof(TempleMessageRecord, entryByte) == 0x11, "entryByte");
static_assert(offsetof(TempleMessageRecord, slot15Value) == 0x14, "slot15Value");
static_assert(offsetof(TempleMessageRecord, statValue) == 0x18, "statValue");

/* the message record of slot 22 (0x7944A8), filled by Slot22 and sent with its event */
TempleMessageRecord &TempleMessageRecordGlobal() { return *reinterpret_cast<TempleMessageRecord *>(reinterpret_cast<uintptr_t>(&::game::info::CSmallTempleInfo::s_instance)); }

}

/* 0x439AB0 (thiscall, two arguments: the object and the flag byte; ret 8): virtual slot 22. Fills the record at 0x7944A8 (kind 8):
   the object's type, race, role byte +0x1D, flags, the counts, the type entry's bytes, the slot 10 and slot 15 values of the object
   at the role's word +0x17C, and the mana of the object's player (0x4B72F0). Then it sends a CEvn_Event of type 0x25C
   (flag not 0) or 0x25A (flag 0) whose data is that record. The original's EH frame only runs the event's destructor while
   unwinding (no catch block), and it is not reproduced here. The engine is not checked for null before the send, as in the original. */
void game::roles::buildings::CSmallTempleRole::Slot22(game::simulation::ObjectBase *obj, uint8_t flag)
{
    TempleMessageRecord &rec = TempleMessageRecordGlobal();
    rec.kind = 8;
    rec.type = static_cast<uint8_t>(obj->type);
    rec.race = static_cast<uint8_t>(obj->Race());
    rec.active = hasTarget;
    rec.one = 1;
    rec.flagBit = obj->HasFlag(ObjectFlags::Working) ? 1 : 0;
    rec.flagD = 0;
    if (*reinterpret_cast<const int32_t *>(entry + 0x1EC) > 0)
        rec.flagD = 1;
    const int player = static_cast<int>(obj->Player());
    rec.countNone = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 0));
    rec.countBuilt = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 1));
    if (hasTarget != 0)
        rec.entryByte = entry[0x1DE];

    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[servedPileId];
    rec.slot10Value = ((uint8_t (CC_THISCALL *)(void *))VFUNC(target, 10))(target);
    rec.slot15Value = static_cast<uint8_t>(target->CallSlot15());
    rec.statValue = static_cast<uint32_t>(S4R_PlayerMana(player));

    const unsigned type = flag != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::CEvn_Event ev(type, 0, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&rec)));
    engine::IEventEngine::Current()->SendAMessage(ev);
}

CC_THISCALL void S4R_CSmallTempleRole_Slot22(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj, uint8_t flag)
{
    self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
}

namespace {

/* the record that the logic step gives to the target's slot 20 (vtable 0x5C2524, a local in the original) */
struct TempleStepRecord {
    const void *vtbl;   /* +0x00: 0x5C2524 */
    uint32_t    type;   /* +0x04: 3 */
    uint32_t    zeroA;  /* +0x08 */
    uint32_t    zeroB;  /* +0x0C */
    uint32_t    value;  /* +0x10: the byte at the type entry's pointer +0x2C4 */
    uint32_t    zeroC;  /* +0x14 */
};
static_assert(sizeof(TempleStepRecord) == 0x18, "TempleStepRecord is 0x18 bytes");

}

/* 0x439A80 (thiscall, one stack argument that is not read; ret 4; not virtual). The object of the id in servedPileId (CObjectList) gets its
   virtual slot 10 with no argument; the answer is true when the full eax of that call is not zero. */
bool game::roles::buildings::CSmallTempleRole::TargetSlot10NonZero()
{
    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[servedPileId];
    const int32_t value = ((int32_t (CC_THISCALL *)(void *))VFUNC(target, 10))(target);
    return value != 0;
}

/* 0x439810 (thiscall, one argument: the object; ret 4): virtual slot 3, the logic step of the small temple. Nearly the same as the
   production building's slot 3 (CProductionBuildingRole::Slot3): when the object's flag 0x200 is set, slot 22 runs with (the object, 1).
   The state byte (+0x04) decides: 1: slot 30 (AcquireTarget) on the object, state 3 when it is true, else the object is registered
   with 0x1F; 2: the counter byte +0x05 above the type entry's byte +0x1E0 clears it, sets state 3 and registers the object with 1,
   otherwise the counter goes up and the object is registered with 0xE; 3: when the byte +0x1D is set, the flag 0x1000 is set and
   0x439A80 (the object of the role's word +0x17C has a slot 10 value that is not 0) holds, the target's slot 20 gets a record of
   vtable 0x5C2524 (type 3, the byte at the entry's pointer +0x2C4), then the role's slot 18 runs with (the object, 1); otherwise the
   object is registered with 0x1F. The original's EH frame only cleans up (no catch block) and is not reproduced here. */
void game::roles::buildings::CSmallTempleRole::Slot3(game::simulation::ObjectBase *obj)
{
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 1);

    if (active == 1) {
        if (AcquireTarget(static_cast<game::simulation::CBuilding *>(obj)))
            active = 3;
        else
            obj->RegisterForLogicUpdate(0x1F);
    } else if (active == 2) {
        const uint8_t limit = entry[0x1E0];
        if (flag05 > limit) {
            flag05 = 0;
            active = 3;
            obj->RegisterForLogicUpdate(1);
        } else {
            flag05 = static_cast<uint8_t>(flag05 + 1);
            obj->RegisterForLogicUpdate(0x0E);
        }
    } else if (active == 3) {
        const bool ready = hasTarget != 0 && obj->HasFlag(ObjectFlags::Working) /* read again: slot 22 ran above */
            && TargetSlot10NonZero();
        if (ready) {
            const uint8_t *valueSource = *reinterpret_cast<const uint8_t *const *>(entry + 0x2C4);
            TempleStepRecord rec{};
            rec.vtbl = reinterpret_cast<const void *>(0x005C2524u);
            rec.type = 3;
            rec.value = *valueSource;
            game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
            target->CallPostEvent(&rec);
            CallSlot18(obj, 1);
        } else {
            obj->RegisterForLogicUpdate(0x1F);
        }
    }
}

CC_THISCALL void S4R_CSmallTempleRole_Slot3(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot3(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CSmallTempleRole_TargetSlot10NonZero(game::roles::buildings::CSmallTempleRole *self, const void *unused)
{
    (void)unused;
    const uint8_t result = self->TargetSlot10NonZero() ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4396B0 (thiscall, two arguments: the object and the target id; ret 8; returns true): virtual slot 19 (see the header) */
bool game::roles::buildings::CSmallTempleRole::Slot19(game::simulation::ObjectBase *obj, uint32_t id)
{
    game::simulation::CSettler &settler = *static_cast<game::simulation::CSettler *>(game::simulation::CObjectList::Instance()[id]);
    CallSlot18(obj, 0);
    if (!NoteEnteredSettler(*this, *obj, id))
        game::statistics::CStatistic::AddClampedAmount(obj->Player());
    HideEnteredSettler(settler);
    SetWalkTargetFromFootprint(settler, *static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[ownerId]));
    StartEnteredWork(*this, *obj, entry);
    return true;
}

uint8_t CC_THISCALL S4R_CSmallTempleRole_Slot19(game::roles::buildings::CSmallTempleRole *self, game::simulation::ObjectBase *obj, uint32_t id)
{
    uint8_t result = self->Slot19(obj, id) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

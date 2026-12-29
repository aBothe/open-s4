/* CProductionBuildingRole.cpp - CProductionBuildingRole (CProductionBuildingRole.hpp): 0x4252C0 (Destruct), 0x4252A0 (slot 2),
   0x436160 (slot 1), 0x425260 (slot 0), 0x436330 (slot 7), 0x436D10 (slot 14), 0x436DC0 (slot 13), 0x437310 (slot 18),
   0x425270 (slot 10), 0x425280 (slot 11), 0x436680 (slot 17), 0x425290 (slot 23), 0x425250 (slot 28).
   0x436690 (slot 3), 0x437120 (slot 22).
   Not rebuilt yet (original code): the stream constructor (around 0x436000) and the factory's inline
   constructor (0x424CE0). */
#include "game/ecosector/EcoVector.hpp"
#include "game/objects/CPile.hpp"
#include "game/map/TileRecord.hpp"
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CProductionBuildingRole.hpp"
#include "game/info/CResourceUpgradeInfo.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/info/CInfoExchange.hpp"
#include "engine/IEventEngine.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CPileManager.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "resources/CGfxManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/CellOffsetTable.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and the constants of the type table */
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
    return CProductionBuildingRole::GlobalTypeId();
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

/* 0x423B60 (thiscall, the vector, the position, the count, the value; ret 0xC): inserts one byte element */
void InsertOneByte(void *vec, void *pos, const void *value)
{
    S4R_EcoVector_InsertBytes(reinterpret_cast<game::ecosector::EcoVector *>(vec), static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pos)), 1, value);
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

    const int8_t *spiral = game::CellOffsetTable::Steps();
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
        CallSlot22(obj, 0);
}

namespace {

/* the message record that slot 22 fills at 0x794AB8 (the info record that 0x4A95A0 resets; the fields after its vtable).
   The names are guesses from the use. */
struct ProductionMessageRecord {
    const void *vtbl;       /* +0x00: the record's vtable, not written here */
    uint32_t    kind;       /* +0x04: 3 */
    uint8_t     type;       /* +0x08: the low byte of the object's type word */
    uint8_t     race;       /* +0x09: the low nibble of the object's playerAndRace */
    uint8_t     active;     /* +0x0A: the role's byte +0x1D */
    uint8_t     one;        /* +0x0B: 1 */
    uint8_t     flagBit;    /* +0x0C: bit 0x1000 of the object's flags, as 0 or 1 */
    uint8_t     zero;       /* +0x0D: 0 */
    uint8_t     pad0E;      /* +0x0E: not written by slot 22 */
    uint8_t     countNone;  /* +0x0F: CountOf(player, type, 0) */
    uint8_t     countBuilt; /* +0x10: CountOf(player, type, 1) */
    uint8_t     entryByte;  /* +0x11: the type entry's byte +0x1DE, written when the role's byte +0x1D is set */
};
static_assert(offsetof(ProductionMessageRecord, entryByte) == 0x11, "entryByte");

/* one listed object's pair of bytes: the slot 15 value, then the slot 10 value */
struct ItemPair {
    uint8_t slot15;
    uint8_t slot10;
};
static_assert(sizeof(ItemPair) == 2, "ItemPair is two bytes");

/* the pairs of list B start at 0x794ACC and the pairs of list A at 0x794AD6 (fixed bases, as the original writes them) */
const uint32_t kPairsListB = (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x14u);
const uint32_t kPairsListA = (reinterpret_cast<uintptr_t>(&::game::info::CResourceUpgradeInfo::Instance()) + 0x1Eu);

/* the virtual slots 10 and 15 of each listed object, stored as pairs from the base (slot 10 first, as the original calls) */
void StoreItemPairs(const uint16_t *begin, const uint16_t *end, ItemPair *pairs)
{
    /* the original leaves the loop out when the begin pointer is null */
    if (begin == nullptr)
        return;
    const unsigned count = game::roles::buildings::WordCount(begin, end);
    for (unsigned i = 0; i < count; i++) {
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[begin[i]];
        pairs[i].slot10 = static_cast<uint8_t>(((uint32_t (CC_THISCALL *)(void *))VFUNC(obj, 10))(obj));
        pairs[i].slot15 = static_cast<uint8_t>(((uint32_t (CC_THISCALL *)(void *))VFUNC(obj, 15))(obj));
    }
}

/* the record that the logic step gives to the target's slot 20 (vtable 0x5C2524, a local in the original) */
struct StepRecord {
    const void *vtbl;   /* +0x00: 0x5C2524 */
    uint32_t    type;   /* +0x04: 3 */
    uint32_t    zeroA;  /* +0x08 */
    uint32_t    zeroB;  /* +0x0C */
    uint32_t    value;  /* +0x10: the byte at the type entry's pointer +0x2C4 */
    uint32_t    zeroC;  /* +0x14 */
};
static_assert(sizeof(StepRecord) == 0x18, "StepRecord is 0x18 bytes");

}

/* 0x437120 (thiscall, two arguments: the object and the flag byte; ret 8): virtual slot 22. Resets the message record at 0x794AB8
   (0x4A95A0) and fills it from the object and the role, stores the pairs of list B and list A, then sends the CEvn_Event 0x25C (flag
   not 0) or 0x25A (flag 0) whose data is that record. The original's EH frame only runs the event object's destructor while
   unwinding (no catch block), and it is not reproduced. The engine is not checked for null before the send, as in the original. */
void game::roles::buildings::CProductionBuildingRole::Slot22(game::simulation::ObjectBase *obj, uint8_t flag)
{
    game::info::CResourceUpgradeInfo &info = game::info::CResourceUpgradeInfo::Instance();
    info.Reset();
    ProductionMessageRecord &rec = *reinterpret_cast<ProductionMessageRecord *>(&info);
    rec.kind = 3;
    rec.race = static_cast<uint8_t>(obj->Race());
    rec.type = static_cast<uint8_t>(obj->type);
    rec.one = 1;
    rec.flagBit = obj->HasFlag(ObjectFlags::Working) ? 1 : 0;
    rec.zero = 0;
    const int player = static_cast<int>(obj->Player());
    rec.countNone = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 0));
    rec.countBuilt = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 1));
    rec.active = hasTarget;
    if (hasTarget != 0)
        rec.entryByte = static_cast<const uint8_t *>(typeEntry)[0x1DE];

    StoreItemPairs(listB, listBEnd, reinterpret_cast<ItemPair *>(kPairsListB));
    StoreItemPairs(listA, listAEnd, reinterpret_cast<ItemPair *>(kPairsListA));

    const unsigned type = flag != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::CEvn_Event ev(type, 0, static_cast<unsigned>(reinterpret_cast<uintptr_t>(&game::info::CResourceUpgradeInfo::Instance())));
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* 0x436690 (thiscall, one argument: the object; ret 4): virtual slot 3, the logic step of the production building. When the object's
   flag 0x200 is set, slot 22 runs with (the object, 1). Then the state byte (+0x04) decides:
   1: slot 30 (AcquireTarget) gives state 3; otherwise the object is registered for the logic update with 0x1F;
   2: the counter byte +0x05 above the type entry's byte +0x1E0 clears it, sets state 3 and registers the object with 1; otherwise the
      counter goes up and the object is registered with 0xE;
   3: when the byte +0x1D is set, the flag 0x1000 is set and the predicates 0x436810, 0x436B40 and 0x436860 hold, the target's slot 20
      gets a record of vtable 0x5C2524 (type 3, the byte at the type entry's pointer +0x2C4), then the role's slot 18 runs with
      (the object, 1); otherwise the object is registered with 0x1F.
   The original's EH frame only cleans up (no catch block) and is not reproduced. */
void game::roles::buildings::CProductionBuildingRole::Slot3(game::simulation::ObjectBase *obj)
{
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 1);

    if (active == 1) {
        if (AcquireTarget(static_cast<game::simulation::CBuilding *>(obj)))
            active = 3;
        else
            obj->RegisterForLogicUpdate(0x1F);
    } else if (active == 2) {
        const uint8_t limit = static_cast<const uint8_t *>(typeEntry)[0x1E0];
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
            && SumListASlot10BelowEight()
            && AllListBSlot10Hold()
            && PickListEntry();
        if (ready) {
            const uint8_t *valueSource = *reinterpret_cast<const uint8_t *const *>(static_cast<const uint8_t *>(typeEntry) + 0x2C4);
            StepRecord rec{};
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

CC_THISCALL void S4R_CProductionBuildingRole_Slot3(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot3(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CProductionBuildingRole_Slot22(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag)
{
    self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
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

/* 0x436520 (thiscall, two arguments: the building and the settler's id; ret 8; al = 1): virtual slot 19. The EH frame of
   the listing is not reproduced (nothing in the body catches). */
bool game::roles::buildings::CProductionBuildingRole::Slot19(game::simulation::ObjectBase *obj, uint32_t id)
{
    game::simulation::CSettler &settler = *static_cast<game::simulation::CSettler *>(game::simulation::CObjectList::Instance()[id]);
    NoteEnteredSettler(*this, *obj, id);
    HideEnteredSettler(settler);
    SetWalkTargetFromFootprint(settler, *static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[ownerId]));
    /* the listing calls CellOfPoint4C (0x420290) on the building and discards the result */
    static_cast<const game::simulation::CBuilding *>(obj)->CellOfPoint4C();
    StartEnteredWork(*this, *obj, typeEntry);
    /* the virtual slot 18 of this role, with (the building, 0) */
    CallSlot18(obj, 0);
    return true;
}

/* 0x436520 (thiscall, two arguments; ret 8): the thunk of CProductionBuildingRole::Slot19 (virtual slot 19) */
uint8_t CC_THISCALL S4R_CProductionBuildingRole_Slot19(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id)
{
    uint8_t r = self->Slot19(obj, id) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
}

namespace {

/* the round-robin search of 0x436860: for i = 1 .. count, the index r = (workB + i) % count (signed division); the first r whose
   table byte is not zero is returned, -1 when there is none (also when count is not positive) */
int32_t FindRoundRobin(const uint8_t *table, uint8_t workB, int32_t count)
{
    for (int32_t i = 1; i <= count; i++) {
        const int32_t r = (static_cast<int32_t>(workB) + i) % count;
        if (table[r] != 0)
            return r;
    }
    return -1;
}

}

/* 0x436860 (thiscall, no arguments; ret 0; returns al, 1 or 0; not virtual): picks the next byte of the byte list (listC) for the
   production. The owner's cell gives the sector S (the record of the cell's tile id at 0x9040FC, the sector table at 0x7798A4).
   Let count be the size of listC (0 when it is null), and workB the position of the last pick.
   - The owner's type 0x16: the round-robin table S.roundRobinAmountsType16 (the first r of FindRoundRobin) gives listC[r] to workA, its table byte
     goes down by one unless it is 100, and workB becomes r; true. Otherwise, when S.byte384 is not 100 the result is false. Else
     total = the sum of S.dwords3B8[0..3]; for slots k = 0, 1, 2 with the value v = S.ByteV3A8(k) not zero and the counter
     S.dwords3B8[k] not above (v * total) / 100 (unsigned), listC[k] goes to workA and the counter goes up; true. Slot 3 needs
     count == 4 and ByteV3A8(3) not zero (no share test); its counter goes up and listC[3] goes to workA. Every path after the gate
     returns true, even when nothing was picked.
   - The owner's type 0x15: the round-robin table S.roundRobinAmountsType15 as above; false when nothing is found.
   - Any other type: false.
   The name is a guess from the use (a pick of a byte of the production list). */
bool game::roles::buildings::CProductionBuildingRole::PickListEntry()
{
    using game::ecosector::CEcoSector;
    game::simulation::ObjectBase *building = CObjectList::Instance()[ownerId];
    const uint32_t cell = static_cast<uint32_t>(static_cast<game::simulation::CBuilding *>(building)->CellOfPoint4C());
    const uint16_t tileId = game::map::Landscape::Get().TileIds()[cell];
    const game::map::TileRecord &record = game::map::TileRecord::At(tileId);
    CEcoSector *const sector = reinterpret_cast<CEcoSector *>(game::ecosector::CEcoSectorManager::Instance().slots[record.EcoSectorIndex()]);

    const uint8_t *const list = listC;
    const int32_t count = list != nullptr
                              ? static_cast<int32_t>(reinterpret_cast<uintptr_t>(listCEnd) - reinterpret_cast<uintptr_t>(list))
                              : 0;

    const auto takeRoundRobin = [&](uint32_t tableAddress, int32_t r) {
        uint8_t *const table = reinterpret_cast<uint8_t *>(static_cast<uintptr_t>(tableAddress));
        workA = list[r];
        if (table[r] != 100)
            table[r] = static_cast<uint8_t>(table[r] - 1);
        workB = static_cast<uint8_t>(r);
    };

    const uint16_t type = building->type;
    if (type == 0x16) {
        const int32_t r = FindRoundRobin(reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(sector->roundRobinAmountsType16.begin)), workB, count);
        if (r >= 0) {
            takeRoundRobin(sector->roundRobinAmountsType16.begin, r);
            return true;
        }
        if (sector->byte384 != 100)
            return false;
        const uint32_t total = sector->dwords3B8[0] + sector->dwords3B8[1] + sector->dwords3B8[2] + sector->dwords3B8[3];
        for (uint32_t k = 0; k < 3; k++) {
            const uint32_t value = sector->ByteV3A8(k);
            if (value == 0)
                continue;
            const uint32_t share = (value * total) / 100u;
            if (sector->dwords3B8[k] <= share) {
                workA = list[k];
                sector->dwords3B8[k]++;
                return true;
            }
        }
        if (list != nullptr && count == 4 && sector->ByteV3A8(3) != 0) {
            workA = list[3];
            sector->dwords3B8[3]++;
        }
        return true;
    }
    if (type == 0x15) {
        const int32_t r = FindRoundRobin(reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(sector->roundRobinAmountsType15.begin)), workB, count);
        if (r < 0)
            return false;
        takeRoundRobin(sector->roundRobinAmountsType15.begin, r);
        return true;
    }
    return false;
}

uint8_t CC_THISCALL S4R_CProductionBuildingRole_PickListEntry(game::roles::buildings::CProductionBuildingRole *self)
{
    const uint8_t result = self->PickListEntry() ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x436810 (thiscall, no argument read; ret 4; not virtual): the sum of the virtual slot 10 results (vtable +0x28) of the objects
   of the first list (listA +0x184, end +0x188) by id. The list's bounds are read again at each step, as the original does, because
   a call may change them. Returns the sum below 8 (signed). */
bool game::roles::buildings::CProductionBuildingRole::SumListASlot10BelowEight()
{
    int32_t sum = 0;
    for (int32_t index = 0;; ++index) {
        const uint16_t *begin = listA;
        if (begin == nullptr)
            break;
        const int32_t count = static_cast<int32_t>(listAEnd - begin);
        if (index >= count)
            break;
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[begin[index]];
        sum += ((int32_t (CC_THISCALL *)(void *))VFUNC(obj, 10))(obj);
    }
    return sum < game::simulation::CPile::kCapacity;
}

/* 0x436B40 (thiscall, no argument read; ret 4; not virtual): true when the virtual slot 10 of each object of the second list
   (listB +0x194, end +0x198) returns nonzero; the first zero gives false. An empty list gives true. The bounds are read again
   at each step. */
bool game::roles::buildings::CProductionBuildingRole::AllListBSlot10Hold()
{
    for (int32_t index = 0;; ++index) {
        const uint16_t *begin = listB;
        if (begin == nullptr)
            return true;
        const int32_t count = static_cast<int32_t>(listBEnd - begin);
        if (index >= count)
            return true;
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[begin[index]];
        if (((int32_t (CC_THISCALL *)(void *))VFUNC(obj, 10))(obj) == 0)
            return false;
    }
}

/* 0x436810 (thiscall, one argument that is not read; ret 4): the thunk of SumListASlot10BelowEight */
uint8_t CC_THISCALL S4R_CProductionBuildingRole_SumListASlot10BelowEight(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj)
{
    (void)obj;
    const uint8_t r = self->SumListASlot10BelowEight() ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x436B40 (thiscall, the object argument is not read; ret 4): the thunk of AllListBSlot10Hold */
uint8_t CC_THISCALL S4R_CProductionBuildingRole_AllListBSlot10Hold(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj)
{
    (void)obj;
    const uint8_t r = self->AllListBSlot10Hold() ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x435F90 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
   runs first; its unwind action (state 0) is IBuildingRole::SetVtableOnly (0x41D840). Then the allocator bytes of the three vectors
   (+0x180, +0x190 and +0x1A0) take the low byte of the stream pointer (the original reads the stream argument's slot), the vectors are
   emptied, and the states 1, 2 and 3 free the first word list, the second word list and the byte list. The vptr is 0x5C4DAC. The version
   must be 2 (else the invalid-map exception). Then the two work counters (the low bytes of two shorts, +0x17C and +0x17D), the first
   list (an unsigned count, then that many words), the second list (the same) and the byte list (an unsigned count, then that many
   shorts, each appended as its low byte). */
game::roles::buildings::CProductionBuildingRole *game::roles::buildings::CProductionBuildingRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);
    msvc6::UnwindGuard onBase([this] { IBuildingRole::SetVtableOnly(); }); /* state 0 */

    const uint8_t allocByte = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(&stream));
    byte180 = allocByte;
    listA = nullptr;
    listAEnd = nullptr;
    listACap = nullptr;
    msvc6::UnwindGuard onListA([this] { /* state 1 */
        game_delete(listA);
        listA = nullptr;
        listAEnd = nullptr;
        listACap = nullptr;
    });
    byte190 = allocByte;
    listB = nullptr;
    listBEnd = nullptr;
    listBCap = nullptr;
    msvc6::UnwindGuard onListB([this] { /* state 2 */
        game_delete(listB);
        listB = nullptr;
        listBEnd = nullptr;
        listBCap = nullptr;
    });
    byte1A0 = allocByte;
    listC = nullptr;
    listCEnd = nullptr;
    listCCap = nullptr;
    msvc6::UnwindGuard onListC([this] { /* state 3 */
        game_delete(listC);
        listC = nullptr;
        listCEnd = nullptr;
        listCCap = nullptr;
    });
    vtable = reinterpret_cast<void *>(0x005C4DACu);

    unsigned version = 0;
    stream >> (&version);
    if (version != 2)
        game::persistence::ThrowInvalidEntityVersion();

    short work = 0;
    stream >> (&work);
    workA = static_cast<uint8_t>(work);
    stream >> (&work);
    workB = static_cast<uint8_t>(work);

    unsigned countA = 0;
    stream >> (&countA);
    for (unsigned i = 0; i < countA; ++i) {
        uint16_t id = 0;
        stream >> (&id);
        InsertOneWord(&byte180, listAEnd, id);
    }

    unsigned countB = 0;
    stream >> (&countB);
    for (unsigned i = 0; i < countB; ++i) {
        uint16_t id = 0;
        stream >> (&id);
        InsertOneWord(&byte190, listBEnd, id);
    }

    unsigned countC = 0;
    stream >> (&countC);
    for (unsigned i = 0; i < countC; ++i) {
        short item = 0;
        stream >> (&item);
        const uint8_t value = static_cast<uint8_t>(item);
        InsertOneByte(&byte1A0, listCEnd, &value);
    }

    onListC.Dismiss();
    onListB.Dismiss();
    onListA.Dismiss();
    onBase.Dismiss();
    return this;
}

/* 0x435F90 (thiscall, one argument: the stream; ret 4; returns this): the thunk of ConstructForLoad */
game::roles::buildings::CProductionBuildingRole *CC_THISCALL S4R_CProductionBuildingRole_ConstructForLoad(game::roles::buildings::CProductionBuildingRole *self, void *stream)
{
    game::roles::buildings::CProductionBuildingRole *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

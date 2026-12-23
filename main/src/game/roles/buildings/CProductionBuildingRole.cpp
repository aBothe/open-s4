/* CProductionBuildingRole.cpp - CProductionBuildingRole (CProductionBuildingRole.hpp): 0x4252C0 (Destruct), 0x4252A0 (slot 2),
   0x436160 (slot 1), 0x425260 (slot 0), 0x436330 (slot 7), 0x436D10 (slot 14), 0x436DC0 (slot 13), 0x437310 (slot 18),
   0x425270 (slot 10), 0x425280 (slot 11), 0x436680 (slot 17), 0x425290 (slot 23), 0x425250 (slot 28).
   0x436690 (slot 3), 0x437120 (slot 22).
   Not rebuilt yet (original code): the stream constructor (around 0x436000) and the factory's inline
   constructor (0x424CE0). */
#include "s4.h"
#include "msvc6.h"
#include "game/roles/buildings/CProductionBuildingRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/info/CInfoRecord.hpp"
#include "engine/IEventEngine.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CPileManager.hpp"
#include "msvc6_stream.h"
#include "resources/CGfxManager.hpp"
#include "game/CPlayerManager.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and the constants of the type table */
#define PRODUCTION_TYPE_ID    GAME_VAR(int, 0x0062921C)   /* the role's type id (slot 0) */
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
    return PRODUCTION_TYPE_ID;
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
#define SPIRAL_CURSOR_TABLE   0x0066E6ED  /* the spiral of the cell offsets: 4-byte steps, dx at -1 and dy at 0 (signed) */

/* 0x423B60 (thiscall, the vector, the position, the count, the value; ret 0xC): inserts one byte element */
void InsertOneByte(void *vec, void *pos, const void *value)
{
    reinterpret_cast<void (CC_THISCALL *)(void *, void *, uint32_t, const void *)>(0x00423B60u)(vec, pos, 1, value);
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

    const int8_t *spiral = reinterpret_cast<const int8_t *>(SPIRAL_CURSOR_TABLE);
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
        reinterpret_cast<void (CC_THISCALL *)(void *, void *, int)>(VFUNC(this, 22))(this, obj, 0);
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
constexpr uint32_t kPairsListB = 0x00794ACCu;
constexpr uint32_t kPairsListA = 0x00794AD6u;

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
    game::info::CInfoRecord *info = reinterpret_cast<game::info::CInfoRecord *>(0x00794AB8u);
    info->Reset();
    ProductionMessageRecord &rec = *reinterpret_cast<ProductionMessageRecord *>(info);
    rec.kind = 3;
    rec.race = static_cast<uint8_t>(obj->Race());
    rec.type = static_cast<uint8_t>(obj->type);
    rec.one = 1;
    rec.flagBit = (static_cast<uint32_t>(obj->flags) & 0x1000u) != 0 ? 1 : 0;
    rec.zero = 0;
    const int player = static_cast<int>(obj->Player());
    rec.countNone = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 0));
    rec.countBuilt = static_cast<uint8_t>(game::buildings::CBuildingLists::Instance().CountOf(player, obj->type, 1));
    rec.active = byte1D;
    if (byte1D != 0)
        rec.entryByte = static_cast<const uint8_t *>(typeEntry)[0x1DE];

    StoreItemPairs(listB, listBEnd, reinterpret_cast<ItemPair *>(kPairsListB));
    StoreItemPairs(listA, listAEnd, reinterpret_cast<ItemPair *>(kPairsListA));

    const unsigned type = flag != 0 ? 0x25Cu : 0x25Au;
    engine::CEvn_Event ev(type, 0, 0x00794AB8u);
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
    const uint32_t objFlags = static_cast<uint32_t>(obj->flags);
    if ((objFlags & 0x200u) != 0)
        ((void (CC_THISCALL *)(void *, void *, int))VFUNC(this, 22))(this, obj, 1);

    if (active == 1) {
        if (((bool (CC_THISCALL *)(void *, void *))VFUNC(this, 30))(this, obj))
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
        const bool ready = byte1D != 0 && (static_cast<uint32_t>(obj->flags) & 0x1000u) != 0 /* read again: slot 22 ran above */
            && SumListASlot10BelowEight()
            && AllListBSlot10Hold()
            && ((bool (CC_THISCALL *)(void *))0x00436860)(this);
        if (ready) {
            const uint8_t *valueSource = *reinterpret_cast<const uint8_t *const *>(static_cast<const uint8_t *>(typeEntry) + 0x2C4);
            StepRecord rec{};
            rec.vtbl = reinterpret_cast<const void *>(0x005C2524u);
            rec.type = 3;
            rec.value = *valueSource;
            game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
            ((void (CC_THISCALL *)(void *, void *))VFUNC(target, 20))(target, &rec);
            ((void (CC_THISCALL *)(void *, void *, int))VFUNC(this, 18))(this, obj, 1);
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
    ((void (CC_THISCALL *)(void *, void *, int32_t))VFUNC(this, 18))(this, obj, 0);
    return true;
}

/* 0x436520 (thiscall, two arguments; ret 8): the thunk of CProductionBuildingRole::Slot19 (virtual slot 19) */
uint8_t CC_THISCALL S4R_CProductionBuildingRole_Slot19(game::roles::buildings::CProductionBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id)
{
    uint8_t r = self->Slot19(obj, id) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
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
    return sum < 8;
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

/* CWorkUpBuildingRole.cpp - CWorkUpBuildingRole (CWorkUpBuildingRole.hpp): 0x425610 (TypeId), 0x425620 (ScalarDeleting), 0x41CF40
   (DestroyBody), 0x425600 (Kind), 0x444030 (SetTableEntry), 0x41CF20 and 0x4449D0 (ReturnTrue, ReturnTrue11), 0x444340 (NoOp),
   0x41CF30 (NoOp23), 0x444730 and 0x4446A0 (FindIdSlot13, FindIdSlot14), 0x444970 (SetFlag10ForAll), 0x444500 (StepAndDraw).
   The debug dump 0x443F40 (Dump) is rebuilt too, and so are slot 3 (0x444350), slot 22 (0x444790) and the slot 6 setup (0x444070).
   Also rebuilt: slot 19 0x4441F0 (shared with CAnimalRanchRole; the same code as CWorkshopBuildingRole's slot 19 without its
   +0x17E part and the 0x4435D0 check, and with slot 18 last). Its SEH frame is not reproduced (see the function). */
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/buildings/CWorkUpBuildingRole.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CPileManager.hpp"
#include "resources/CGfxManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "game/info/CResourceUpgradeInfo.hpp"
#include "engine/IEventEngine.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/map/Landscape.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and constants */
#define WORKUP_KIND           2                            /* the constant of slot 28 (its meaning is not known) */

/* the object's flags (+0x14) and the test of the value (slot 15 of the object) */
#define WORKUP_OBJECT_VSLOT_15 15

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

/* the destructor body and the scalar deleting destructor use the IBuildingRole vptr (0x5C4244) and the game's free (0x5AFEF6) */

namespace game {
namespace roles {
namespace buildings {

/* the count of the id list: (end - begin) / 2, zero for a null begin */
int CWorkUpBuildingRole::ListCount() const
{
    return idsBegin ? (int)(idsEnd - idsBegin) : 0;
}

/* 0x444650 (thiscall, one argument, unused; ret 4): see the header. The result starts true and is cleared by an object whose
   byte +0x45 is not above its byte +0x46 (unsigned); the walk does not stop there. The object is read without a null check,
   as the original does. */
bool CWorkUpBuildingRole::AllIdsAmountAboveByte46(game::simulation::ObjectBase *unused)
{
    (void)unused;
    bool result = true;
    if (idsBegin == nullptr)
        return result;
    const int count = ListCount();
    for (unsigned i = 0; i < static_cast<unsigned>(count); ++i) {
        const game::simulation::CPile *pile = static_cast<const game::simulation::CPile *>(CObjectList::Instance()[idsBegin[i]]);
        if (!(pile->amountByte > pile->claimedItemCount))
            result = false;
    }
    return result;
}

/* 0x425610 (thiscall, no arguments; ret 0) */
int CWorkUpBuildingRole::TypeId()
{
    return CWorkUpBuildingRole::GlobalTypeId();
}

/* 0x425620 (thiscall, one argument: the flags; ret 4) */
CWorkUpBuildingRole *CWorkUpBuildingRole::ScalarDeleting(unsigned flags)
{
    DestroyBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x41CF40 (thiscall, no arguments; ret 0) */
void CWorkUpBuildingRole::DestroyBody()
{
    game_delete(idsBegin);
    idsBegin = nullptr;
    idsEnd = nullptr;
    idsCap = 0;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x425600 (thiscall, no arguments; ret 0) */
int CWorkUpBuildingRole::Kind()
{
    return WORKUP_KIND;
}

/* 0x444030 (thiscall, one argument: the object; ret 4) */
void CWorkUpBuildingRole::SetTableEntry(game::simulation::ObjectBase *object)
{
    if (object == nullptr)
        return;
    uint32_t kindPart = (uint32_t)(static_cast<unsigned>(object->Race()));
    uint32_t index = kindPart * kBuildingTypeKindStep + object->type;
    tableEntry = BuildingTypeEntry(index);
}

/* 0x41CF20 (thiscall, no arguments; ret 0) */
bool CWorkUpBuildingRole::ReturnTrue()
{
    return true;
}

/* 0x4449D0 (thiscall, no arguments; ret 0) */
bool CWorkUpBuildingRole::ReturnTrue11()
{
    return true;
}

/* 0x444340 (thiscall, one argument, unused; ret 4) */
void CWorkUpBuildingRole::NoOp(int unused)
{
}

/* 0x41CF30 (thiscall, two arguments, unused; ret 8) */
/* 0x444500 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5, shared with CAnimalRanchRole. The
   base step (slot 4) on the object; the building image (0x586370, the job counters at +0x4C); the group record's byte (the table
   0x7D19C4) at out+0x2CB; the level image (StoreLevelImage, when the level is not zero); the base's 0x429930; when the target
   (targetId) has byte +0x49 equal to 1 and the role's byte +0x1D is 1, the record 0x4544B0 at out+0xC8; then the found object
   (word +0x17E): one record (0x41A2A0) at out+0x218 when its byte +0x49 is 1; then the listed ids (+0x184 to +0x188), one each. */
void game::roles::buildings::CWorkUpBuildingRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    const uint32_t player = building.Player();
    StorePlayerColour(record, player);
    StoreLevelImage(record);
    StoreBaseImages(record, player);
    StoreTargetImage(record.targets[0]);
    game::simulation::DrawRecord::PileImage *next = record.piles;
    AddObjectRecord(fallbackObjectId, next);
    AddListedRecords(idsBegin, idsEnd, next);
}

void CWorkUpBuildingRole::NoOp23(int a, int b)
{
}

/* the loop of 0x444730 and 0x4446A0: the objects of the list in order, the first one whose slot 15 answers the value gives its id */
bool CWorkUpBuildingRole::FindListedId(int value, int &id)
{
    for (int i = 0; i < ListCount(); ++i) {
        game::simulation::ObjectBase *object = CObjectList::Instance()[idsBegin[i]];
        int answer = static_cast<int>(object->CallSlot15());          /* WORKUP_OBJECT_VSLOT_15 (ObjectBase slot 15) */
        if (answer == value) {
            id = idsBegin[i];
            return true;
        }
    }
    return false;
}

/* 0x444730 (thiscall, one argument: the value; ret 4): slot 13. Without a match the answer is 0. */
int CWorkUpBuildingRole::FindIdSlot13(int value)
{
    int id;
    return FindListedId(value, id) ? id : 0;
}

/* 0x4446A0 (thiscall, one argument: the value; ret 4): slot 14. Without a match (0x4446F2) the object of the id in fallbackObjectId
   is asked the same way; its id is the answer when it gives the value, else 0. No null check, as the original. */
int CWorkUpBuildingRole::FindIdSlot14(int value)
{
    int id;
    if (FindListedId(value, id))
        return id;
    game::simulation::ObjectBase *main = CObjectList::Instance()[fallbackObjectId];
    int answer = static_cast<int>(main->CallSlot15());            /* WORKUP_OBJECT_VSLOT_15 (ObjectBase slot 15) */
    return answer == value ? fallbackObjectId : 0;
}

/* 0x444970 (thiscall, two arguments: the flag, one unused; ret 8) */
void CWorkUpBuildingRole::SetFlag10ForAll(int unused, uint8_t set)
{
    for (int i = 0; i < ListCount(); ++i) {
        game::simulation::ObjectBase *object = CObjectList::Instance()[idsBegin[i]];
        if (set)
            object->AddFlag(ObjectFlags::Marked);
        else
            object->RemoveFlag(ObjectFlags::Marked);
    }
}

/* one answer pair of slot 22: the slot 15 value, then the slot 10 value (the list's pairs at the record's +0x14, the
   answer of the word +0x17E object at +0x1E) */
struct WorkUpAnswer {
    uint8_t slot15;
    uint8_t slot10;
};

/* the info record CResourceUpgradeInfo (0x794AB8, 0x34 bytes) as slot 22 fills it; the global is read through Instance() */
struct WorkUpProductionRecord {
    const void *vtable;                    /* +0x00: the record's vtable (set by the game, not written here) */
    uint32_t    mode;                      /* +0x04: 3 */
    uint8_t     objectType;                /* +0x08: the low byte of the object's type (word +0x0C) */
    uint8_t     race;                      /* +0x09: the object's race (ObjectBase::Race) */
    uint8_t     roleFlag;                  /* +0x0A: the role's byte +0x1D */
    uint8_t     one;                       /* +0x0B: 1 */
    uint8_t     selected;                  /* +0x0C: 1 when the object's flag 0x1000 is set */
    uint8_t     zero;                      /* +0x0D: 0 */
    uint8_t     ffByte;                    /* +0x0E: 0xFF */
    uint8_t     countUnderConstruction;    /* +0x0F: CountOf(player, type, mode 0) */
    uint8_t     countFinished;             /* +0x10: CountOf(player, type, mode 1) */
    uint8_t     tableByte;                 /* +0x11: the table entry's byte +0x1DE, when the role's byte +0x1D is not 0 */
    uint8_t     pad12[0x14 - 0x12];
    uint8_t     answerBytes[0x1E - 0x14];  /* +0x14: the WorkUpAnswer pairs, one per listed id */
    WorkUpAnswer target;                   /* +0x1E: the answer of the object of word +0x17E (no range check, as the original) */
    uint8_t     rest[0x34 - 0x20];         /* +0x20: not used by this code */
};
static_assert(sizeof(WorkUpProductionRecord) == 0x34, "CResourceUpgradeInfo is 0x34 bytes");
static_assert(offsetof(WorkUpProductionRecord, target) == 0x1E, "target");

/* the virtual slot 15 and slot 10 of an object, as the bytes the original stores (al) */
static uint8_t WorkUpSlot15Of(game::simulation::ObjectBase *obj)
{
    void **vt = *reinterpret_cast<void ***>(obj);
    return static_cast<uint8_t>(((int32_t (CC_THISCALL *)(void *))vt[15])(obj));
}

static uint8_t WorkUpSlot10Of(game::simulation::ObjectBase *obj)
{
    void **vt = *reinterpret_cast<void ***>(obj);
    return ((uint8_t (CC_THISCALL *)(void *))vt[10])(obj);
}

/* 0x444790 (thiscall, two arguments: the object and the flag; ret 8): virtual slot 22, the work-up production event. The EH frame is
   not reproduced: its only unwind action destroys the local CEvn_Event, which the normal path never destroys (the event is a plain value
   here). The record CResourceUpgradeInfo (0x794AB8) is reset and filled as in the workshop (the object's type, race, the role's byte +0x1D,
   the flag 0x1000, the counts of 0x4261D0 with mode 0 and mode 1, the table byte when +0x1D is set, and 0xFF). Each listed id gets its answer
   pair (slot 15, then slot 10) from +0x14; the object of word +0x17E gets its pair at +0x1E. The event 0x25C (flag not 0) or 0x25A (flag 0)
   with the record's address as lParam goes to the event engine. */
void game::roles::buildings::CWorkUpBuildingRole::Slot22(game::simulation::ObjectBase *obj, uint8_t flag)
{
    game::info::CResourceUpgradeInfo &record = game::info::CResourceUpgradeInfo::Instance();
    record.Reset();
    WorkUpProductionRecord &info = *reinterpret_cast<WorkUpProductionRecord *>(&record);
    info.mode = 3;
    info.objectType = static_cast<uint8_t>(obj->type);
    info.race = static_cast<uint8_t>(obj->Race());
    info.roleFlag = hasTarget;
    info.one = 1;
    info.selected = obj->HasFlag(ObjectFlags::Working) ? 1 : 0;
    info.zero = 0;
    info.ffByte = 0xFF;
    game::buildings::CBuildingLists &lists = game::buildings::CBuildingLists::Instance();
    const int player = static_cast<int>(obj->Player());
    info.countUnderConstruction = static_cast<uint8_t>(lists.CountOf(player, obj->type, 0));
    info.countFinished = static_cast<uint8_t>(lists.CountOf(player, obj->type, 1));
    if (hasTarget != 0)
        info.tableByte = reinterpret_cast<const uint8_t *>(tableEntry)[0x1DE];

    WorkUpAnswer *answers = reinterpret_cast<WorkUpAnswer *>(info.answerBytes);
    for (uint32_t i = 0; i < static_cast<uint32_t>(ListCount()); ++i) {
        /* the list and the object are read again for each call, as the original does */
        answers[i].slot10 = WorkUpSlot10Of(CObjectList::Instance()[idsBegin[i]]);
        answers[i].slot15 = WorkUpSlot15Of(CObjectList::Instance()[idsBegin[i]]);
    }

    if (fallbackObjectId != 0) {
        game::simulation::ObjectBase *found = CObjectList::Instance()[fallbackObjectId];
        info.target.slot10 = WorkUpSlot10Of(found);
        info.target.slot15 = WorkUpSlot15Of(CObjectList::Instance()[fallbackObjectId]);
    }

    engine::CEvn_Event ev(flag != 0 ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen, 0u, static_cast<unsigned>(reinterpret_cast<uintptr_t>(&record)));
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* 0x444350 (thiscall, one argument: the object; ret 4): virtual slot 3, the logic step of the work-up building. The original's EH frame
   is not reproduced: its only unwind action destroys the local CEntityEvent, which the normal path never destroys.
   The object's flag 0x200 (selected) runs slot 22 with 1 first. Then by the role's state byte (+4, active):
   1: when slot 30 (the acquire of the target) is false, the object is registered for the logic update with 0x1F; else active = 3.
   2: when flag05 (+5) is above the table byte +0x1E0, flag05 = 0, active = 3 and the registration with 1; else flag05 + 1 and the
      registration with 0xE.
   3: without byte +0x1D, or without the flag 0x1000, or when the target's slot 10 answer (the word +0x17E object) is 8 or more, or when
      AllIdsAmountAboveByte46 is false: the registration with 0x1F. Else the target (targetId) gets the event of type 3 with the byte of the
      table at +0x2C4 (index 1 when the target's type is 0x15 and the byte +0x17C was below 5, which then counts up; index 0 otherwise, and
      the byte is cleared to 0 at 5 or more), by its slot 20; then slot 18 runs with 1. */
void game::roles::buildings::CWorkUpBuildingRole::Slot3(game::simulation::ObjectBase *obj)
{
    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 1);

    if (active == 1) {
        const uint8_t acquired = AcquireTarget(static_cast<game::simulation::CBuilding *>(obj));
        if (acquired == 0) {
            obj->RegisterForLogicUpdate(0x1F);
            return;
        }
        active = 3;
        return;
    }
    if (active == 2) {
        if (flag05 > reinterpret_cast<const uint8_t *>(tableEntry)[0x1E0]) {
            flag05 = 0;
            active = 3;
            obj->RegisterForLogicUpdate(1);
        } else {
            flag05 = static_cast<uint8_t>(flag05 + 1);
            obj->RegisterForLogicUpdate(0xE);
        }
        return;
    }
    if (active != 3)
        return;

    if (hasTarget == 0 || !obj->HasFlag(ObjectFlags::Working)) {
        obj->RegisterForLogicUpdate(0x1F);
        return;
    }
    game::simulation::ObjectBase *waiting = CObjectList::Instance()[fallbackObjectId];
    const int32_t answer = static_cast<int32_t>(waiting->CallGetHealth()); /* a full eax: cmp with 8, signed */
    if (answer >= game::simulation::CPile::kCapacity || !AllIdsAmountAboveByte46(obj)) {
        obj->RegisterForLogicUpdate(0x1F);
        return;
    }

    game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
    unsigned index = 0;
    if (target->type == 0x15) {
        if (byte17C >= 5) {
            byte17C = 0;
        } else {
            byte17C = static_cast<uint8_t>(byte17C + 1);
            index = 1;
        }
    }
    const uint8_t *table = *reinterpret_cast<const uint8_t *const *>(static_cast<const uint8_t *>(tableEntry) + 0x2C4);

    game::tasks::CEntityEvent ev;
    ev.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524u));
    ev.event = 3;
    ev.type = 0;
    ev.data0 = 0;
    ev.data1 = table[index];
    ev.data2 = 0;
    target->CallPostEvent(&ev);
    ev.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C2524u)); /* the original stores the vtable again before the next call */
    CallSlot18(obj, 1);
}

}
}
}

/* the hook thunks (thiscall; each ends in its own ret N) */
CC_THISCALL int S4R_CWorkUpBuildingRole_TypeId(game::roles::buildings::CWorkUpBuildingRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CWorkUpBuildingRole *S4R_CWorkUpBuildingRole_ScalarDeleting(game::roles::buildings::CWorkUpBuildingRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_DestroyBody(game::roles::buildings::CWorkUpBuildingRole *self)
{
    self->DestroyBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CWorkUpBuildingRole_Kind(game::roles::buildings::CWorkUpBuildingRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_SetTableEntry(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *object)
{
    self->SetTableEntry(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CWorkUpBuildingRole_ReturnTrue(game::roles::buildings::CWorkUpBuildingRole *self)
{
    auto result = self->ReturnTrue();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CWorkUpBuildingRole_ReturnTrue11(game::roles::buildings::CWorkUpBuildingRole *self)
{
    auto result = self->ReturnTrue11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_NoOp(game::roles::buildings::CWorkUpBuildingRole *self, int unused)
{
    self->NoOp(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x444070 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the work-up building. The base init (0x42A160),
   the flag byte and the word at +0x17C and +0x17E are cleared, and the id list is emptied (the original's copy 0x434940 of the empty
   range gives the list's begin as its end). Then, for each item of the type entry (the count at +0x39, items of 16 bytes from +0x3C),
   a pile is created at the object's cell plus the item's offsets (CPileManager::Create), the pile gets the object's id (0x41A400),
   it is hidden when the item's byte +0x41 is 1, and by the item's kind: kind 0 stores the id in the word +0x17E, kind 1 adds it to the
   id list. Then the role is active, slot 22 runs when the object is selected, and the object is registered for the logic update with 2. */
void game::roles::buildings::CWorkUpBuildingRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);
    byte17C = 0;
    fallbackObjectId = 0;
    idsEnd = idsBegin;

    const uint8_t *tbl = reinterpret_cast<const uint8_t *>(tableEntry);
    int32_t count = static_cast<int8_t>(tbl[0x39]);
    int32_t width = game::map::Landscape::Get().Size();
    for (int32_t i = 0; i < count; ++i) {
        const uint8_t *item = tbl + 16 * i;
        int32_t cell = static_cast<int32_t>(obj->CellIndex());
        int32_t x = cell % width;
        int32_t y = cell / width;
        int id = game::simulation::CPileManager::Instance()->Create(
            x + static_cast<int8_t>(item[0x3C]),
            y + static_cast<int8_t>(item[0x3D]),
            static_cast<uint8_t>(static_cast<int8_t>(item[0x3E])),
            0,
            static_cast<unsigned>(static_cast<int8_t>(item[0x3F])),
            static_cast<uint8_t>(static_cast<int8_t>(item[0x40])),
            static_cast<uint8_t>(static_cast<int8_t>(item[0x41])),
            static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(item + 0x44)),
            static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(item + 0x48)));
        game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[id];
        GivePileToOwner(pile, obj->id);
        if (item[0x41] == 1)
            pile->RemoveFlag(game::simulation::ObjectFlags::Visible);

        int8_t kind = static_cast<int8_t>(item[0x3F]);
        if (kind == 0)
            fallbackObjectId = static_cast<uint16_t>(id);
        else if (kind == 1)
            InsertOneWord(&idsAllocator, idsEnd, id);
    }
    active = 1;

    if (obj->HasFlag(game::simulation::ObjectFlags::Selected))
        CallSlot22(obj, 0);
    obj->RegisterForLogicUpdate(2);
}

CC_THISCALL void S4R_CWorkUpBuildingRole_Slot6(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkUpBuildingRole_StepAndDraw(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CWorkUpBuildingRole_NoOp23(game::roles::buildings::CWorkUpBuildingRole *self, int a, int b)
{
    self->NoOp23(a, b);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_CWorkUpBuildingRole_FindIdWithValue13(game::roles::buildings::CWorkUpBuildingRole *self, int value)
{
    auto result = self->FindIdSlot13(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CWorkUpBuildingRole_FindIdWithValue14(game::roles::buildings::CWorkUpBuildingRole *self, int value)
{
    auto result = self->FindIdSlot14(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_SetFlag10ForAll(game::roles::buildings::CWorkUpBuildingRole *self, int unused, uint8_t set)
{
    self->SetFlag10ForAll(unused, set);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL bool S4R_CWorkUpBuildingRole_AllIdsAmountAboveByte46(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *unused)
{
    const bool result = self->AllIdsAmountAboveByte46(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* the count of a uint16 list as the original computes it: 0 for a null begin, else (end - begin) shifted right by one (signed) */
static uint32_t WorkUpListCount(const uint16_t *begin, const uint16_t *end)
{
    if (begin == nullptr)
        return 0;
    const int32_t bytes = static_cast<int32_t>(reinterpret_cast<uintptr_t>(end) - reinterpret_cast<uintptr_t>(begin));
    return static_cast<uint32_t>(bytes >> 1);
}

/* 0x443F40 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump (see the header) */
void game::roles::buildings::CWorkUpBuildingRole::Dump(msvc6::OStream &os)
{
    game::roles::IBuildingRole::Dump(os);
    os << ' '; os << 2u; os << ' ';
    os << ' '; os << static_cast<int>(byte17C); os << ' ';
    os << ' '; os << fallbackObjectId; os << ' ';
    const uint32_t count = WorkUpListCount(idsBegin, idsEnd);
    os << ' '; os << static_cast<unsigned>(count); os << ' ';
    for (uint32_t i = 0; i < count; ++i) {
        os << ' '; os << idsBegin[i]; os << ' ';
    }
}

void CC_THISCALL S4R_CWorkUpBuildingRole_Dump(game::roles::buildings::CWorkUpBuildingRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x443DF0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. IBuildingRole::LoadFromStream (0x428D70)
   runs first; its unwind action is IBuildingRole::SetVtableOnly (0x41D840). The id vector comes next (state 1 of the original: its
   unwind action frees the vector, 0x41E3C0). The allocator byte is set from an uninitialized argument byte in the original; it is never
   read, so 0 is stored. Then the vptr 0x5C4E30 and the version: 1 (the byte +0x17C is 0) or 2 (a short, its low byte at +0x17C); any
   other version throws the invalid-map exception. The word +0x17E, the count and that many words (each appended to the vector). */
game::roles::buildings::CWorkUpBuildingRole *game::roles::buildings::CWorkUpBuildingRole::ConstructForLoad(msvc6::IStream &stream)
{
    LoadFromStream(stream);

    msvc6::UnwindGuard onBase([this] { IBuildingRole::SetVtableOnly(); });
    idsAllocator = 0;
    idsBegin = nullptr;
    idsEnd = nullptr;
    idsCap = 0;
    msvc6::UnwindGuard onIds([this] {
        game_delete(idsBegin);
        idsBegin = nullptr;
        idsEnd = nullptr;
        idsCap = 0;
    });
    vtable = reinterpret_cast<void *>(EXE_ADDRESS(0x005C4E30));

    uint32_t version = 0;
    stream >> (&version);
    if (version == 1) {
        byte17C = 0;
    } else if (version == 2) {
        short value = 0;
        stream >> (&value);
        byte17C = static_cast<uint8_t>(value);
    } else {
        game::persistence::ThrowInvalidEntityVersion();
    }
    stream >> (&fallbackObjectId);

    uint32_t count = 0;
    stream >> (&count);
    for (uint32_t i = 0; i < count; ++i) {
        uint16_t id = 0;
        stream >> (&id);
        InsertOneWord(&idsAllocator, idsEnd, id);
    }

    onIds.Dismiss();
    onBase.Dismiss();
    return this;
}

CC_THISCALL game::roles::buildings::CWorkUpBuildingRole *S4R_CWorkUpBuildingRole_ConstructForLoad(game::roles::buildings::CWorkUpBuildingRole *self, void *stream)
{
    game::roles::buildings::CWorkUpBuildingRole *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_Slot22(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *obj, uint8_t flag)
{
    self->Slot22(obj, flag);
    S4R_NO_TAIL_JUMP();
}

/* 0x4441F0 (thiscall, two arguments: the object and the target id; ret 8; returns true): virtual slot 19 (see the header) */
bool game::roles::buildings::CWorkUpBuildingRole::Slot19(game::simulation::ObjectBase *obj, uint32_t id)
{
    game::simulation::CSettler &settler = *static_cast<game::simulation::CSettler *>(game::simulation::CObjectList::Instance()[id]);
    NoteEnteredSettler(*this, *obj, id);
    HideEnteredSettler(settler);
    SetWalkTargetFromFootprint(settler, *static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[ownerId]));
    StartEnteredWork(*this, *obj, tableEntry);
    CallSlot18(obj, 0);
    return true;
}

uint8_t CC_THISCALL S4R_CWorkUpBuildingRole_Slot19(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *obj, uint32_t id)
{
    uint8_t result = self->Slot19(obj, id) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CWorkUpBuildingRole_Slot3(game::roles::buildings::CWorkUpBuildingRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot3(obj);
    S4R_NO_TAIL_JUMP();
}

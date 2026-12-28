/* CMineRole.cpp - CMineRole (CMineRole.hpp): 0x434B10 (TypeId), 0x434B30 (ScalarDeleting), 0x434B00 (Kind), 0x434F80 (SetTableEntry),
   0x434B20 and 0x435530 (ReturnTrue, ReturnTrue11), 0x434AF0 (ReturnZero), 0x435540 (EnsureOwnerTask), 0x435430 (StepAndDraw),
   0x4352E0 (slot 3, StartObjectTask), 0x435560 (slot 14, FindIdForKey), 0x434FC0 (slot 6, Slot6).
   The destructor body 0x434B50 is rebuilt (DtorBody); slot 6 0x434FC0 (Slot6, the setup) too. The debug dump 0x434D80 (Dump) too. Not rebuilt (original code):
   slot 19 0x4351A0, slot 22 0x435CA0, slot 23 0x435880 (see the header). */
#include "util/SUShortVector.hpp"
#include "s4.h"
#include "game/objects/CBuilding.hpp"
#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/info/CResourceUpgradeInfo.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/buildings/CMineRole.hpp"
#include "game/EntityConstants.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/roles/buildings/BuildingTypeTable.hpp"
#include "game/roles/buildings/BuildingConstants.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/buildings/BuildingFootprint.hpp"
#include "game/buildings/CBuildingLists.hpp"
#include "resources/CGfxManager.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CTextMsgHandler.hpp"
#include "engine/IEventEngine.hpp"
#include "util/ByteRanges.hpp"
#include "util/SUShortVector.hpp"
#include "UnwindGuard.hpp"
#include "msvc6_stream.h"
#include "io/stream/ReadEscapedChar.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/map/Landscape.hpp"
#include "util/DumpEscapedChar.hpp"
#include "game/CGameType.hpp"
#include "game/ai/CAIMain.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* game globals and constants */
#define MINE_KIND             7                            /* the constant of slot 28 (its meaning is not known) */
#define MINE_TASK_10          0x10                         /* the task given to the owner (slot 17) */
#define MINE_TEXT_ID          0x9DE                        /* the text of the message of slot 3 (its meaning is not known) */

/* the virtual slot 15 of an object (ObjectBase::ReturnZero15 unless the class overrides it) */
static uint32_t ObjectSlot15(game::simulation::ObjectBase *object)
{
    return object->CallSlot15();
}


/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

namespace game {
namespace roles {
namespace buildings {

/* 0x434B10 (thiscall, no arguments; ret 0) */
int CMineRole::TypeId()
{
    return CMineRole::GlobalTypeId();
}

/* 0x434B30 (thiscall, one argument: the flags; ret 4) */
CMineRole *CMineRole::ScalarDeleting(unsigned flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x434B50 (thiscall, no arguments; ret 0): the destructor body. The second list (+0x19C) is freed and its three words are
   cleared, then the first list (+0x18C) likewise, then the vptr becomes 0x5C4244. */
void CMineRole::DtorBody()
{
    typedef void (CC_CDECL *FreeFn)(void *);
    const FreeFn freeBlock = reinterpret_cast<FreeFn>(EXE_ADDRESS(0x005AFEF6));
    freeBlock(ids2Begin);
    ids2Begin = nullptr;
    ids2End = nullptr;
    ids2StorageEnd = nullptr;
    freeBlock(idsBegin);
    idsBegin = nullptr;
    idsEnd = nullptr;
    idsStorageEnd = nullptr;
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C4244));
}

/* 0x434B00 (thiscall, no arguments; ret 0) */
int CMineRole::Kind()
{
    return MINE_KIND;
}

/* 0x434F80 (thiscall, one argument: the object; ret 4) */
void CMineRole::SetTableEntry(game::simulation::ObjectBase *object)
{
    if (object == nullptr)
        return;
    uint32_t kindPart = (uint32_t)(static_cast<unsigned>(object->Race()));
    uint32_t index = kindPart * kBuildingTypeKindStep + object->type;
    tableEntry = BuildingTypeEntry(index);
}

/* 0x434B20 (thiscall, no arguments; ret 0) */
bool CMineRole::ReturnTrue()
{
    return true;
}

/* 0x435530 (thiscall, no arguments; ret 0) */
bool CMineRole::ReturnTrue11()
{
    return true;
}

/* 0x434AF0 (thiscall, one argument, unused; ret 4) */
int CMineRole::ReturnZero(int unused)
{
    return 0;
}

/* 0x435430 (thiscall, two arguments: the object and the out block; ret 8): virtual slot 5. The base step (slot 4) on the
   object; the building image (0x586370, the job counters at +0x4C); the group record's byte (the table 0x7D19C4, 48 bytes per
   group) at out+0x2CB; the base's 0x429930 (the out block and the object's group); when the target object (targetId) has byte
   +0x49 equal to 1 and the role's byte +0x1D is 1, the record 0x4544B0 at out+0xC8; then the found object (word +0x17E): one
   record (0x41A2A0) at out+0x218 when its byte +0x49 is 1; then the listed ids (+0x18C to +0x190), one record each. */
void game::roles::buildings::CMineRole::StepAndDraw(game::simulation::CBuilding &building, game::simulation::DrawRecord &record)
{
    DrawBuilding(building, record);
    const uint32_t player = building.Player();
    StorePlayerColour(record, player);
    StoreBaseImages(record, player);
    StoreTargetImage(record.targets[0]);
    game::simulation::DrawRecord::PileImage *next = record.piles;
    AddObjectRecord(watchedObjectId, next);
    AddListedRecords(idsBegin, idsEnd, next);
}

void CMineRole::NoOp23(int a, int b)
{
}

/* 0x435540 (thiscall, one argument, unused; ret 4) */
void CMineRole::EnsureOwnerTask(int unused)
{
    game::simulation::ObjectBase *owner = CObjectList::Instance()[ownerId];
    if (owner->HasNoFlag(ObjectFlags::OnUpdateList))
        owner->RegisterForLogicUpdate(MINE_TASK_10);
}

/* 0x435EE0 (thiscall, one stack argument that the original never reads; ret 4; not virtual). The fifteen signed bytes of table1A8
   are summed; the sum is divided by 15 with truncation toward zero (the listing's multiply by 0x88888889, shift 3 and sign fix-up). */
int32_t CMineRole::AverageTable1A8()
{
    int32_t sum = 0;
    for (int32_t i = 0; i < 15; i++)
        sum += static_cast<int8_t>(table1A8[i]);
    return sum / 15;
}

/* 0x4352E0 (thiscall, one argument: the object; ret 4): virtual slot 3. When the object has flag 0x200 (Selected), the role's slot 22
   runs with (object, 1). Then the state (active, +0x04) decides:
   1: the role's slot 30 (this, object) true makes the state 3 with flag05 0; false gives the object task 0x1F.
   2: flag05 above the limit (the table entry's byte 0x1E0, at least 4) makes the state 3, flag05 0 and task 1; otherwise flag05 + 1
      and task 0xE.
   3: when hasTarget is set, the object has flag 0x1000 and the object at +0x17E has health below 8, the table average 0x435EE0 counts
      the steps (counter1B8: 0 after a positive average, else +1). Above 15 the message MINE_TEXT_ID is shown when the object's
      player is the local one, and the counter restarts. Then 0x435890 runs on (this, object). Any other path gives task 0x1F.
   Other states do nothing. */
void CMineRole::StartObjectTask(game::simulation::ObjectBase *object)
{
    if (object->HasFlag(ObjectFlags::Selected))
        CallSlot22(object, 1);

    switch (active) {
    case 1:
        if (AcquireTarget(static_cast<game::simulation::CBuilding *>(object))) {
            active = 3;
            flag05 = 0;
        } else {
            object->RegisterForLogicUpdate(0x1F);
        }
        return;
    case 2: {
        uint8_t limit = static_cast<uint8_t *>(tableEntry)[0x1E0];
        if (limit < 4)
            limit = 4;
        if (flag05 > limit) {
            active = 3;
            flag05 = 0;
            object->RegisterForLogicUpdate(1);
        } else {
            flag05 = static_cast<uint8_t>(flag05 + 1);
            object->RegisterForLogicUpdate(0xE);
        }
        return;
    }
    case 3:
        break;
    default:
        return;
    }

    /* state 3 */
    if (hasTarget == 0 || !object->HasFlag(ObjectFlags::Working)) {
        object->RegisterForLogicUpdate(0x1F);
        return;
    }
    game::simulation::ObjectBase *watched = CObjectList::Instance()[watchedObjectId];
    if (static_cast<int32_t>(watched->CallGetHealth()) >= game::simulation::CPile::kCapacity) {
        object->RegisterForLogicUpdate(0x1F);
        return;
    }
    const int32_t average = AverageTable1A8();
    if (average > 0)
        counter1B8 = 0;
    else
        counter1B8 = counter1B8 + 1;
    if (counter1B8 > 0xF) {
        if (object->Player() == static_cast<unsigned>(game::CPlayerManager::LocalPlayer())) {
            game::CTextMsgHandler::ShowMessageAt(MINE_TEXT_ID, static_cast<int>(object->Player()),
                                                 object->pos.x, static_cast<int16_t>(object->pos.y));
        }
        counter1B8 = 0;
    }
    RunWork(object);
}

/* 0x435890 (thiscall, one argument: the object; ret 4; not virtual). When byte +0x17D is zero, 0x4359E0 runs with the object first.
   Then, when the byte is zero, the function returns. Otherwise the byte is decremented and 0x435B30 runs with the object. When 0x435B30
   gives true, the byte at the pointer stored at the table entry's +0x2C4 is the kind of the event {vtable 0x5C2524, 3, 0, 0, kind, 0};
   the target object (the id at +0x08) gets it through its virtual slot 20 (0x50), then 0x435EA0 runs with (object, 1). When it gives
   false, 0x435EA0 runs with (object, 0) and the object gets the logic-update task 0x0E. Both paths then set active 2 and flag05 0.
   The EH frame of the original is not reproduced: its state word only guards the event record, and its unwinding only stores the
   vtable again (no other effect). */
void CMineRole::RunWork(game::simulation::ObjectBase *obj)
{
    if (takeDelay == 0)
        TakeOneFromSecondList(obj);
    if (takeDelay == 0)
        return;
    takeDelay = static_cast<uint8_t>(takeDelay - 1);
    if (MarkRandomCell(obj)) {
        const uint8_t *kind = *reinterpret_cast<const uint8_t *const *>(static_cast<const char *>(tableEntry) + 0x2C4);
        game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 3, 0, 0, static_cast<int>(*kind), 0};
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        target->CallPostEvent(&event);
        ShiftTable1A8(obj, 1);
    } else {
        ShiftTable1A8(obj, 0);
        obj->RegisterForLogicUpdate(0x0E);
    }
    active = 2;
    flag05 = 0;
}

/* 0x435560 (thiscall, one argument: the key; ret 4): virtual slot 14. The listed ids (+0x18C to +0x190, 16-bit each) are read in
   order: the first whose object gives the key from its slot 15 is the answer. When none does, the word at +0x17E is the answer
   if its object gives the key, else 0. */
uint32_t CMineRole::FindIdForKey(int32_t key)
{
    const int32_t count = idsBegin != nullptr ? static_cast<int32_t>(idsEnd - idsBegin) : 0;
    for (int32_t i = 0; i < count; ++i) {
        const uint16_t id = idsBegin[i];
        if (static_cast<int32_t>(ObjectSlot15(CObjectList::Instance()[id])) == key)
            return id;
    }
    if (static_cast<int32_t>(ObjectSlot15(CObjectList::Instance()[watchedObjectId])) == key)
        return watchedObjectId;
    return 0;
}

/* 0x434FC0 (thiscall, one argument: the object; ret 4): virtual slot 6, the setup of the mine. The base init, the state (active 1,
 * flag05 0), the object's task 2, the word +0x17E cleared, the id list at +0x188 (begin +0x18C, end +0x190) emptied (0x434940 gives the
 * new end), the 15 bytes at +0x1A8 cleared, then for each trade pile record of the footprint (16 bytes from +0x3C, the count is the byte
 * +0x39) a pile is made at the cell plus the record's offsets (0x3C, 0x3D) with the kind (+0x3E) and the role kind (+0x3F); the pile is
 * owned by the object and its flag 0x100 is cleared when the byte +0x41 is 1; a role kind 0 sets word +0x17E to the pile id, a role
 * kind 1 appends the id to the list at +0x188. The second list (+0x19C, end +0x1A0) is emptied, the byte +0x17C zeroed and +0x17D set to
 * 10, 0x4355F0 runs with the object (its global flag at 0x794AC6 is cleared first), slot 22 with (object, 0) when the flag 0x200 is set,
 * and the counter +0x1B8 is zeroed. */
void CMineRole::Slot6(game::simulation::ObjectBase *obj)
{
    RoleBaseInit(this, obj);

    active = 1;
    flag05 = 0;
    obj->RegisterForLogicUpdate(0x02);

    watchedObjectId = 0;

    /* the list at +0x188: S4R_WordCopyUnchecked (0x434940; cdecl, three arguments: end, end, begin; the result is the new end),
       then S4R_SUShortVector_DestroyRange (0x434930) on the list struct */
    uint16_t *const end = idsEnd;
    uint16_t *const newEnd = S4R_WordCopyUnchecked(end, end, idsBegin);
    S4R_SUShortVector_DestroyRange(reinterpret_cast<util::SUShortVector *>(&listWord188), newEnd, end);
    idsEnd = newEnd;

    for (int k = 0; k < 0xF; ++k) {
        table1A8[k] = 0;
    }

    const auto *const fp = static_cast<const game::buildings::BuildingFootprint *>(tableEntry);
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t cell = static_cast<int32_t>(obj->CellIndex());
    for (int j = 0; j < fp->tradePileCount; ++j) {
        /* the record j at fp + 16 j + 0x3C (see the storage and trading setup: the same layout) */
        const uint8_t *const rec = reinterpret_cast<const uint8_t *>(fp) + 0x3C + 16 * j;
        const int32_t x = cell % width + static_cast<int8_t>(rec[0]);
        const int32_t y = cell / width + static_cast<int8_t>(rec[1]);

        /* 0x41B1D0 (the pile manager; thiscall, nine stack arguments) */
        const int pileIndex = game::simulation::CPileManager::Instance()->Create(x, y, static_cast<uint8_t>(rec[2]), 0, static_cast<unsigned>(static_cast<int8_t>(rec[3])), static_cast<uint8_t>(rec[4]), static_cast<uint8_t>(rec[5]), static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(rec + 8)), static_cast<uint16_t>(*reinterpret_cast<const uint32_t *>(rec + 12)));
        game::simulation::ObjectBase *const pile = game::simulation::CObjectList::Instance()[pileIndex];
        GivePileToOwner(pile, obj->id);
        if (rec[5] == 1) {
            pile->RemoveFlag(ObjectFlags::Visible);
        }
        const int8_t roleKind = static_cast<int8_t>(rec[3]);
        if (roleKind == 0) {
            watchedObjectId = static_cast<uint16_t>(pileIndex);
        } else if (roleKind == 1) {
            InsertOneWord(&listWord188, idsEnd, pileIndex);
        }
    }

    takeDelay = 10;

    /* the second list (+0x19C begin, +0x1A0 end): the copy of the words from end to begin is empty, so the end becomes the begin */
    ids2End = ids2Begin;
    markCellKind = 0;

    /* 0x4355F0 (thiscall, one argument: the object; ret 4); the global flag at 0x794AC6 is cleared before it */
    game::roles::buildings::CMineRole::StatByteE() = 0;
    FillSecondList(obj);

    if (obj->HasFlag(game::simulation::ObjectFlags::Selected)) {
        CallSlot22(obj, 0);
    }

    counter1B8 = 0;
}

}
}
}

/* the hook thunks (thiscall; each ends in its own ret N) */
CC_THISCALL int S4R_CMineRole_TypeId(game::roles::buildings::CMineRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::buildings::CMineRole *S4R_CMineRole_ScalarDeleting(game::roles::buildings::CMineRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CMineRole_Kind(game::roles::buildings::CMineRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMineRole_SetTableEntry(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *object)
{
    self->SetTableEntry(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CMineRole_ReturnTrue(game::roles::buildings::CMineRole *self)
{
    auto result = self->ReturnTrue();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CMineRole_ReturnTrue11(game::roles::buildings::CMineRole *self)
{
    auto result = self->ReturnTrue11();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CMineRole_ReturnZero(game::roles::buildings::CMineRole *self, int unused)
{
    auto result = self->ReturnZero(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CMineRole_EnsureOwnerTask(game::roles::buildings::CMineRole *self, int unused)
{
    self->EnsureOwnerTask(unused);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CMineRole_StepAndDraw(game::roles::buildings::CMineRole *self, game::simulation::CBuilding *building,
    game::simulation::DrawRecord *record)
{
    self->StepAndDraw(*building, *record);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CMineRole_Slot6(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot6(obj);
    S4R_NO_TAIL_JUMP();
}

/* 0x435CA0 (thiscall, two arguments: the object and the flag; ret 8): the thunk of CMineRole::Slot22 (virtual slot 22) */
void CC_THISCALL S4R_CMineRole_Slot22(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *object, int32_t flag)
{
    self->Slot22(object, static_cast<uint8_t>(flag));
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CMineRole_NoOp23(game::roles::buildings::CMineRole *self, int a, int b)
{
    self->NoOp23(a, b);
    S4R_NO_TAIL_JUMP();
}

/* the count of a uint16 list as the original computes it: 0 for a null begin, else (end - begin) shifted right by one (signed) */
static uint32_t MineListCount(const uint16_t *begin, const uint16_t *end)
{
    if (begin == nullptr)
        return 0;
    const int32_t bytes = static_cast<int32_t>(reinterpret_cast<uintptr_t>(end) - reinterpret_cast<uintptr_t>(begin));
    return static_cast<uint32_t>(bytes >> 1);
}

/* 0x435CA0 (thiscall, two arguments: the object and the flag, of which only the low byte counts; ret 8): virtual slot 22. The
   original's EH frame (fs:[0], the unwind of a local CEvn_Event) is NOT reproduced: its FuncInfo (0x60EF18) has no try blocks,
   and the normal path calls no destructor. The globals 0x794AB8 (the lParam of the event) to 0x794AE6 are the object's fields,
   the table values of 0x4261D0 (the building table, read with the object's player, its type and the mode 0 and 1 of the
   original), the hasTarget and the footprint's byte 0x1DE (kept when hasTarget is zero), and the value of 0x435EE0. The pairs at 0x794ACC
   (byte +0 = slot 15, byte +1 = slot 10) are the listed objects' values; the word 0x17E object gives 0x794AD7 and 0x794AD6. The
   event is 0x25C when the flag is set, else 0x25A, with the lParam 0x794AB8, sent to the event engine. */
void game::roles::buildings::CMineRole::Slot22(game::simulation::ObjectBase *object, uint8_t flag)
{
    game::roles::buildings::CMineRole::StatKind() = 3;
    game::roles::buildings::CMineRole::StatDword14() = 0;
    game::roles::buildings::CMineRole::StatDword1E() = 0;
    game::roles::buildings::CMineRole::StatDword22() = 0;
    game::roles::buildings::CMineRole::StatDword18() = 0;
    game::roles::buildings::CMineRole::StatDword26() = 0;
    game::roles::buildings::CMineRole::StatWord1C() = 0;
    game::roles::buildings::CMineRole::StatDword2A() = 0;
    game::roles::buildings::CMineRole::StatDword2E() = 0;

    game::roles::buildings::CMineRole::StatRace() = static_cast<uint8_t>(object->Race());
    game::roles::buildings::CMineRole::StatTypeLow() = static_cast<uint8_t>(object->type);
    game::roles::buildings::CMineRole::StatByteB() = 1;
    game::roles::buildings::CMineRole::StatByteD() = 0;
    game::roles::buildings::CMineRole::StatWorking() = object->HasFlag(game::simulation::ObjectFlags::Working) ? 1 : 0;
    /* 0x4261D0 with the player (the byte +0x20 >> 4), the type and the mode 0, then 1 */
    const uint32_t player = static_cast<uint32_t>(object->Player());
    game::roles::buildings::CMineRole::StatCount0() = static_cast<uint8_t>(S4R_CBuildingLists_CountOf(
        (&game::buildings::CBuildingLists::Instance()), static_cast<int>(player), static_cast<int>(object->type), 0));
    game::roles::buildings::CMineRole::StatCount1() = static_cast<uint8_t>(S4R_CBuildingLists_CountOf(
        (&game::buildings::CBuildingLists::Instance()), static_cast<int>(player), static_cast<int>(object->type), 1));
    game::roles::buildings::CMineRole::StatByteA() = hasTarget;
    if (hasTarget != 0)
        game::roles::buildings::CMineRole::StatFootprint() = static_cast<const game::buildings::BuildingFootprint *>(tableEntry)->inhabitant;
    game::roles::buildings::CMineRole::StatByteE() = static_cast<uint8_t>(AverageTable1A8());

    /* the id list (+0x18C to +0x190): both values of each listed object, no test (the pairs are written in full) */
    uint8_t *const pairs = reinterpret_cast<uint8_t *>(EXE_ADDRESS(0x00794ACC));
    for (uint32_t i = 0; idsBegin != nullptr && i < MineListCount(idsBegin, idsEnd); ++i) {
        game::simulation::ObjectBase *listed = game::simulation::CObjectList::Instance()[idsBegin[i]];
        pairs[2 * i + 1] = static_cast<uint8_t>(listed->CallGetHealth());
        pairs[2 * i] = static_cast<uint8_t>(listed->CallSlot15());
    }

    /* the object of word +0x17E: its slot 10 and slot 15 */
    game::simulation::ObjectBase *watched = game::simulation::CObjectList::Instance()[watchedObjectId];
    game::roles::buildings::CMineRole::StatByte1F() = static_cast<uint8_t>(watched->CallGetHealth());
    game::roles::buildings::CMineRole::StatByte1E() = static_cast<uint8_t>(watched->CallSlot15());

    /* the event: 0x25C with the flag (its low byte), else 0x25A; the lParam is the address 0x794AB8; wParam 0 */
    const unsigned eventType = (flag != 0) ? engine::EvnEventType::kInfoPanelRefresh : engine::EvnEventType::kInfoPanelOpen;
    engine::CEvn_Event event(eventType, 0, static_cast<unsigned>(reinterpret_cast<uintptr_t>(&game::info::CResourceUpgradeInfo::Instance())));
    engine::IEventEngine::Current()->SendAMessage(event);
}

/* 0x434D80 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump (see the header) */
void game::roles::buildings::CMineRole::Dump(msvc6::OStream &os)
{
    game::roles::IBuildingRole::Dump(os);
    os << ' '; os << 1u; os << ' ';
    os << ' '; os << static_cast<int>(markCellKind); os << ' ';
    os << ' '; os << static_cast<int>(takeDelay); os << ' ';
    os << ' '; os << watchedObjectId; os << ' ';
    os << ' '; os << word180; os << ' ';
    os << ' '; os << word182; os << ' ';
    os << ' '; os << word184; os << ' ';
    const uint32_t count1 = MineListCount(idsBegin, idsEnd);
    os << ' '; os << static_cast<unsigned>(count1); os << ' ';
    for (uint32_t i = 0; i < count1; ++i) {
        os << ' '; os << idsBegin[i]; os << ' ';
    }
    const uint32_t count2 = MineListCount(ids2Begin, ids2End);
    os << ' '; os << static_cast<unsigned>(count2); os << ' ';
    for (uint32_t j = 0; j < count2; ++j) {
        os << ' '; os << ids2Begin[j]; os << ' ';
    }
    /* the 15 bytes of table1A8 go through the original's char writer 0x40BAA0 (cdecl: the stream, the byte, the separator ' ') */
    for (int k = 0; k < 15; ++k)
        util::DumpEscapedChar(os, static_cast<char>(table1A8[k]), ' ');
}

void CC_THISCALL S4R_CMineRole_Dump(game::roles::buildings::CMineRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x4355F0 (thiscall, one argument: the object; ret 4; no EH frame): the keys of the object's type (see the header). Each key's id
 * (FindIdForKey, virtual slot 14) is appended at the end of the second list (the vector object at +0x198, its end read after the
 * lookup), then byte +0x17C is set. A type outside 14..18 changes nothing. */
void game::roles::buildings::CMineRole::FillSecondList(game::simulation::ObjectBase *obj)
{
    const uint16_t type = obj->type;
    if (type < 0xE || type > 0x12) {
        return;
    }

    /* the jump table at 0x435860 in the order of the types 14..18, and the keys and the byte of each case */
    static const uint8_t kKeys[5][3] = {
        {9, 0x18, 0x0B},
        {0x18, 9, 0x0B},
        {0x0B, 9, 0x18},
        {9, 0x18, 0x0B},
        {0x18, 9, 0x0B},
    };
    static const uint8_t kMarkCellKindByType[5] = {0x50, 0x20, 0x30, 0x10, 0x40};

    const int index = type - 0xE;
    for (int i = 0; i < 3; ++i) {
        /* the lookup is slot 14 of the vtable (FindIdForKey, 0x435560) */
        const int id = static_cast<int>(CallSlot14(kKeys[index][i]));
        InsertOneWord(&listWord198, ids2End, id);
    }
    markCellKind = kMarkCellKindByType[index];
}

/* 0x435EA0 (thiscall, two stack arguments: the object (never read) and the flag, of which only the low byte is read; ret 8; not
   virtual). The table +0x1A8 loses its first byte: byte k takes byte k+1 for k = 0 to 13 (the 15th byte stays as it was, and is then
   overwritten). The 15th byte becomes 100 when the flag's low byte is not zero, else 0. */
void game::roles::buildings::CMineRole::ShiftTable1A8(const void *unused, uint32_t flag)
{
    (void)unused;
    for (int k = 0; k < 14; ++k)
        table1A8[k] = table1A8[k + 1];
    table1A8[14] = (static_cast<uint8_t>(flag) != 0) ? 100 : 0;
}

/* 0x4359E0 (thiscall, one argument: the object; ret 4; not virtual; the EH frame of the listing is not reproduced: nothing in the body
   catches). The second list (+0x19C) is searched from its start: the first pile (the object of the listed id) whose byte +0x45 is above
   its byte +0x46 gives one item (TakeAmount 1). The result is 2 when that index is not the first, else 10; without a pile the result is 0.
   Then the trade-price value v of the object's player (CAIMain::AiPlayerValue, the player is the high nibble of byte +0x20) decides
   byte +0x17D: when v is above 1, the word +0x17E object's slot 10 value and the random generator of the running game (CGameType
   of CStateGame, counter and seed) add to the result; with v of 3 or more and no result the draw adds 10 to +0x17D (when its top
   word is below 0x40000000), with v = 2 the draw gives v + 3 when its top word is below 0x0CCC0000. Finally the result is added to
   +0x17D (both as bytes). The generator draws are Step() (counter up, seed = seed * 0x6C078965 + 1, the new seed returned). */
void game::roles::buildings::CMineRole::TakeOneFromSecondList(game::simulation::ObjectBase *obj)
{
    int32_t result = 0;
    uint32_t i = 0;
    for (;;) {
        if (ids2Begin == nullptr)
            break;
        const uint32_t count = MineListCount(ids2Begin, ids2End);
        if (i >= count)
            break;
        const uint16_t id = ids2Begin[i];
        game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(CObjectList::Instance()[id]);
        if (pile->amountByte > pile->claimedItemCount) {
            pile->TakeAmount(1);
            result = (i != 0) ? 2 : 10;
            break;
        }
        ++i;
    }

    const int32_t v = game::ai::CAIMain::AiPlayerValue(static_cast<int>(obj->Player()));
    if (v > 1) {
        game::simulation::ObjectBase *watched = CObjectList::Instance()[watchedObjectId];
        const int32_t slot10 = static_cast<int32_t>(watched->CallGetHealth());
        if (result > 0) {
            if (slot10 < 4)
                takeDelay = static_cast<uint8_t>(takeDelay + result + v + 3);
            else
                takeDelay = static_cast<uint8_t>(takeDelay + result + v);
            return;
        }
        if (slot10 < 2) {
            const uint32_t draw = game::CGameType::Running().random.Step();
            if (v >= 3) {
                if ((draw & 0xFFFF0000u) < 0x40000000u)
                    takeDelay = static_cast<uint8_t>(takeDelay + 10);
                return;
            }
            if ((draw & 0xFFFF0000u) < 0x0CCC0000u)
                result = v + 3;
        }
    }
    takeDelay = static_cast<uint8_t>(takeDelay + result);
}

/* 0x435B30 (thiscall, one argument: the object; ret 4; not virtual; no EH frame in the listing). The player's value v (AiPlayerValue)
   gives n = max(v, 1) rounds, the flag a = (v != 0) and the cap (3 when v < 2, 3 - v for v = 2, 0 for v >= 3). In each round the game
   generator (CGameType::Current, the draw is Step()) gives an index of 6 bits (bits 16..21 of the new seed) into the offset table
   0x66E6EC (dx, dy as signed bytes, 4 bytes each). The cell at the object's position plus the offset (x = low word, unsigned; y =
   high word, signed) is used only when both coordinates are below the map width (0x6829A8, unsigned) and its high nibble equals
   byte +0x17C. Then a second draw gives t = (draw >> 16) & 3, capped at the cap; when t is below the cell's low nibble the cell is
   set to (byte +0x17C | new low nibble), the new nibble being (low - 1) when low > a, else a, and the function returns true. The
   cell grid is at 0x681E0C with the row width W (cell = y * W + x). Without a mark it returns false. */
bool game::roles::buildings::CMineRole::MarkRandomCell(game::simulation::ObjectBase *obj)
{
    const int32_t v = game::ai::CAIMain::AiPlayerValue(static_cast<int>(obj->Player()));
    const int32_t n = (v > 1) ? v : 1;
    const int32_t flagA = (v != 0) ? 1 : 0;
    int32_t cap = 3;
    if (v >= 3)
        cap = 0;
    else if (v > 1)
        cap = 3 - v;

    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    uint8_t *const grid = game::map::Landscape::Get().LevelBytes();
    for (int32_t pass = 0; pass < n; ++pass) {
        const uint32_t draw = game::CGameType::Current()->NextRandom();
        const uint32_t index = (draw >> 16) & 0x3Fu;
        const int32_t dx = static_cast<int8_t>(*reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(EXE_ADDRESS(0x0066E6ECu) + index * 4u)));
        const int32_t dy = static_cast<int8_t>(*reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(EXE_ADDRESS(0x0066E6EDu) + index * 4u)));
        const uint32_t x = static_cast<uint32_t>(obj->pos.X() + dx);
        const uint32_t y = static_cast<uint32_t>(obj->pos.Y() + dy);
        if (y < width && x < width) {
            const uint32_t cellIndex = y * width + x;
            const uint8_t cell = grid[cellIndex];
            if ((cell & 0xF0) == markCellKind) {
                const int32_t t0 = static_cast<int32_t>((game::CGameType::Current()->NextRandom() >> 16) & 3u);
                const int32_t t = (t0 > cap) ? cap : t0;
                const int32_t low = cell & 0x0F;
                if (t < low) {
                    const int32_t value = (low > flagA) ? low - 1 : flagA;
                    grid[cellIndex] = static_cast<uint8_t>(markCellKind | value);
                    return true;
                }
            }
        }
    }
    return false;
}

/* 0x4355F0 (thiscall, one argument: the object; ret 4): the thunk of CMineRole::FillSecondList */
void CC_THISCALL S4R_CMineRole_FillSecondList(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *obj)
{
    self->FillSecondList(obj);
    S4R_NO_TAIL_JUMP();
}

/* 0x434BB0 (thiscall, one stack argument: the stream; ret 4; returns this): the load constructor (see the header). The base is
   IBuildingRole::LoadFromStream (0x428D70); its unwind action is SetVtableOnly (0x41D840). The two id vectors are made empty before the
   vptr: the allocator byte of each is the low byte of the stream argument's own stack slot in the original, stored as 0 here. Their unwind
   actions are the vector free 0x41E3C0 (state 1: the first vector at +0x188; state 2: the second at +0x198). Then the version (1), the
   bytes, the words, the two lists (InsertN, 0x41E3F0, at each list's end) and the 15 table bytes (0x40BC30, cdecl: stream, the byte's
   address, 1, rebuilt as io::stream::ReadEscapedChar). The counter +0x1B8 is zeroed last. */
game::roles::buildings::CMineRole *game::roles::buildings::CMineRole::ConstructForLoad(msvc6::IStream &stream)
{
    IBuildingRole::LoadFromStream(stream);
    msvc6::UnwindGuard onBaseThrow([this] { IBuildingRole::SetVtableOnly(); }); /* 0x41D840 */

    listWord188 = 0; /* the allocator byte of the first list (the original stores the stream slot's byte) */
    idsBegin = nullptr;
    idsEnd = nullptr;
    idsStorageEnd = nullptr;
    msvc6::UnwindGuard onVector1Throw([this] { S4R_SUShortVector_Free(reinterpret_cast<util::SUShortVector *>(&listWord188)); }); /* 0x41E3C0 on +0x188 */
    listWord198 = 0;
    ids2Begin = nullptr;
    ids2End = nullptr;
    ids2StorageEnd = nullptr;
    msvc6::UnwindGuard onVector2Throw([this] { S4R_SUShortVector_Free(reinterpret_cast<util::SUShortVector *>(&listWord198)); }); /* 0x41E3C0 on +0x198 */
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C5C98u));

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();

    short raw = 0;
    stream >> (&raw);
    markCellKind = static_cast<uint8_t>(raw);
    stream >> (&raw);
    takeDelay = static_cast<uint8_t>(raw);
    stream >> (&watchedObjectId);
    stream >> (&word180);
    stream >> (&word182);
    stream >> (&word184);

    unsigned count = 0;
    stream >> (&count);
    for (unsigned i = 0; i < count; ++i) {
        uint16_t value = 0;
        stream >> (&value);
        S4R_SUShortVector_InsertN(reinterpret_cast<util::SUShortVector *>(&listWord188), idsEnd, 1, &value); /* 0x41E3F0 */
    }
    stream >> (&count);
    for (unsigned i = 0; i < count; ++i) {
        uint16_t value = 0;
        stream >> (&value);
        S4R_SUShortVector_InsertN(reinterpret_cast<util::SUShortVector *>(&listWord198), ids2End, 1, &value); /* 0x41E3F0 */
    }

    for (int i = 0; i < 15; ++i)
        ::io::stream::ReadEscapedChar(stream, reinterpret_cast<char *>(&table1A8[i]), true); /* 0x40BC30, skipws on */
    counter1B8 = 0;

    onVector2Throw.Dismiss();
    onVector1Throw.Dismiss();
    onBaseThrow.Dismiss();
    return this;
}

/* 0x4349F0 (thiscall, no arguments; ret 0; returns this): see CMineRole.hpp */
game::roles::buildings::CMineRole *game::roles::buildings::CMineRole::Construct()
{
    S4R_RoleBaseConstruct428D10(this);
    *reinterpret_cast<uintptr_t *>(this) = EXE_ADDRESS(0x005C5C98u);
    markCellKind = 0;
    takeDelay = 0;
    watchedObjectId = 0;
    word180 = 0;
    word182 = 0;
    word184 = 0;
    /* the allocator byte of the first list: the original stores an uninitialised stack byte here (MSVC6's empty allocator), so 0 */
    *reinterpret_cast<uint8_t *>(&listWord188) = 0;
    idsBegin = nullptr;
    idsEnd = nullptr;
    idsStorageEnd = nullptr;
    /* the allocator byte of the second list: the same uninitialised stack byte, stored as 0 */
    *reinterpret_cast<uint8_t *>(&listWord198) = 0;
    ids2Begin = nullptr;
    ids2End = nullptr;
    ids2StorageEnd = nullptr;
    for (int i = 0; i < 15; ++i)
        table1A8[i] = 0;
    counter1B8 = 0;
    return this;
}

/* 0x4349F0 (thiscall, no arguments; ret 0; returns this): the thunk of CMineRole::Construct */
game::roles::buildings::CMineRole *CC_THISCALL S4R_CMineRole_Construct(game::roles::buildings::CMineRole *self)
{
    game::roles::buildings::CMineRole *const result = self->Construct();
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
    return result;
}

/* the hook entry of ConstructForLoad (0x434BB0: thiscall, one stack argument, the stream; ret 4; returns this) */
game::roles::buildings::CMineRole *CC_THISCALL S4R_CMineRole_ConstructForLoad(game::roles::buildings::CMineRole *self, void *stream)
{
    game::roles::buildings::CMineRole *const result = self->ConstructForLoad(*static_cast<msvc6::IStream *>(stream));
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

/* 0x434B50 (thiscall, no arguments; ret 0): the thunk of CMineRole::DtorBody */
void CC_THISCALL S4R_CMineRole_DtorBody(game::roles::buildings::CMineRole *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x4352E0 (thiscall, one argument: the object; ret 4): the thunk of CMineRole::StartObjectTask (virtual slot 3) */
void CC_THISCALL S4R_CMineRole_StartObjectTask(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *object)
{
    self->StartObjectTask(object);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CMineRole_AverageTable1A8(game::roles::buildings::CMineRole *self, const void *unused)
{
    (void)unused;
    const int32_t result = self->AverageTable1A8();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x435560 (thiscall, one argument: the key; ret 4): the thunk of CMineRole::FindIdForKey (virtual slot 14) */
uint32_t CC_THISCALL S4R_CMineRole_FindIdForKey(game::roles::buildings::CMineRole *self, int32_t key)
{
    uint32_t r = self->FindIdForKey(key);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4351A0 (thiscall, two arguments: the building and the settler's id; ret 8; al = 1): virtual slot 19. The EH frame of
   the listing is not reproduced (nothing in the body catches). The walk target is 0, 0 for the race nibble 0. */
bool game::roles::buildings::CMineRole::Slot19(game::simulation::ObjectBase *obj, uint32_t id)
{
    game::simulation::CSettler &settler = *static_cast<game::simulation::CSettler *>(game::simulation::CObjectList::Instance()[id]);
    NoteEnteredSettler(*this, *obj, id);
    if (static_cast<unsigned>(obj->Race()) == 0) {
        settler.role->walkX = 0.0f;
        settler.role->walkY = 0.0f;
    } else {
        SetWalkTargetFromFootprint(settler, *static_cast<game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[ownerId]));
    }
    HideEnteredSettler(settler);
    active = 2;
    flag05 = 0;
    obj->RegisterForLogicUpdate(0x0E);
    return true;
}

/* 0x4351A0 (thiscall, two arguments: the building and the object id; ret 8): the thunk of CMineRole::Slot19 (virtual slot 19) */
uint8_t CC_THISCALL S4R_CMineRole_Slot19(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *obj, uint32_t id)
{
    uint8_t r = self->Slot19(obj, id) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CMineRole_RunWork(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *object)
{
    self->RunWork(object);
}

/* 0x435980 (thiscall, no arguments; ret 0): CMineRole::FillFirstPile. See the header. */
void game::roles::buildings::CMineRole::FillFirstPile()
{
    uint32_t pileId = 0;
    if (ids2Begin != nullptr) {
        const int32_t bytes = static_cast<int32_t>(reinterpret_cast<uintptr_t>(ids2End) - reinterpret_cast<uintptr_t>(ids2Begin));
        if ((bytes >> 1) != 0)
            pileId = ids2Begin[0];
    }
    game::simulation::ObjectBase *const pile = game::simulation::CObjectList::Instance()[pileId];
    if (pile == nullptr || pile->kind != game::simulation::ObjectKind::Pile)
        return;
    const int32_t amount = static_cast<int32_t>(static_cast<game::simulation::CPile *>(pile)->GetAmountByte());   /* the pile's amount byte; slot 10 of CPile is GetAmountByte (only CPile has this kind) */
    const int32_t room = game::simulation::CPile::kCapacity - static_cast<int32_t>(static_cast<game::simulation::CPile *>(pile)->reservedRoomCount) - amount;
    if (room > 0)
        static_cast<game::simulation::CPile *>(pile)->AddAmount(room);
}

/* 0x435980 thunk (thiscall, no arguments; ret 0) */
void CC_THISCALL S4R_CMineRole_FillFirstPile(game::roles::buildings::CMineRole *self)
{
    self->FillFirstPile();
    S4R_NO_TAIL_JUMP();
}

/* 0x4359E0 (thiscall, one argument: the object; ret 4): the thunk of CMineRole::TakeOneFromSecondList */
void CC_THISCALL S4R_CMineRole_TakeOneFromSecondList(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *obj)
{
    self->TakeOneFromSecondList(obj);
    S4R_NO_TAIL_JUMP();
}

/* 0x435EA0 (thiscall, two stack arguments; ret 8): the thunk of CMineRole::ShiftTable1A8 */
void CC_THISCALL S4R_CMineRole_ShiftTable1A8(game::roles::buildings::CMineRole *self, const void *unused, uint32_t flag)
{
    self->ShiftTable1A8(unused, flag);
    S4R_NO_TAIL_JUMP();
}

/* 0x435B30 (thiscall, one argument: the object; ret 4; the result is al): the thunk of CMineRole::MarkRandomCell */
uint8_t CC_THISCALL S4R_CMineRole_MarkRandomCell(game::roles::buildings::CMineRole *self, game::simulation::ObjectBase *obj)
{
    const uint8_t result = self->MarkRandomCell(obj) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

/**
 * @file CThiefRole.cpp
 * @brief CThiefRole (RTTI, vtable 0x5C98C0, role id 0x13 = THIEF), derived from ISelectableSettlerRole
 * @details
 *   `src/game/roles/settlers/CThiefRole.cpp` (with `CThiefRole.hpp`)
 *   Construct (0x45D7F0: ISelectableSettlerRole::Construct, the byte +0x30 (undefined in the original, stored as 0; BUGS.md row 138), the list sentinel at +0x34, dword +0x38 and +0x3C = 0, byte +0x40 = 0; hooked). Also hooked: ResetQueue (0x45DB70, slot 3), RandomWalk (0x45DC90, slot 6), LogicUpdate (0x45DCC0, slot 7; the states 6, 21, 22), AdjustWalkValue (0x45DE00, slot 8; the states 21, 22), CellOfOwnerTeam (0x45E660, stdcall helper of the handler; the cell's record against the owner's team), RoleId (0x45D860), Slot0Value (0x45D870), ScalarDelete (0x45D880), Assign (0x45DBD0), CreateTask (0x45DC10), Release (0x45DC40), LogicStep (0x45DE70), QueueStep (0x45E160). HandleEvent (0x45E190, slot 14: the jump table on the event type 7, 9, 17, 24, 25; the others logged; the goal sends through GoalTable::Send and SendOwnGoal). Load (0x45D900, the loader constructor: the base load 0x452CC0, the byte +0x30 from the stream argument's stack slot (BUGS.md row 140), the list sentinel and one node per entry read through the persistence registry 0x4088D0 and the RTTI cast 0x5B03B0 (cdecl, five arguments), the version (1 only; else the settler exception 0x5B0280 through ThrowSettlerLoadError), the carry +0x40 and the byte +0x0C as 16-bit values). Not reproduced: the EH frame of 0x45D900 (its handler only restores the chain). Original: slot 1 (the dump 0x45DA60); the helpers 0x452FF0, 0x458C10, 0x41A8C0, 0x470C70 (the helper 0x452E80 is rebuilt, see CEventHelper.cpp), 0x526010, 0x41B6F0, the trace 0x4F69B0 and the manager/AI vtable calls are called as original. Also hooked: RemoveId (0x4AF230, the thief's TailCall calls it, see CInputProcessor_Selection.cpp). Checked: checkrets 2144 hooks, 0 mismatches; seed trace dark-test (`1-dark-test.map`) 6/6 IDENTICAL with the thief hooks skipped and on (the dark-test may not reach the handler, so HandleEvent and CellOfOwnerTeam are not confirmed in a game run).
 */

/* CThiefRole.cpp - CThiefRole (CThiefRole.hpp): 0x45D7F0 (Construct), 0x45E160 (QueueStep, slot 9), 0x45DE70 (LogicStep, slot 10),
   0x45DC40 (Release, slot 16), 0x45DBD0 (Assign, slot 11), 0x45DC10 (CreateTask, slot 5), 0x45D880 (ScalarDelete, slot 2),
   0x45D870 (Slot0Value, slot 0), 0x45D860 (RoleId, slot 18) */
#include "engine/ExeImage.hpp"
#include "game/objects/CPile.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/simulation/CPileManager.hpp"
#include "game/EntityConstants.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/roles/settlers/CThiefRole.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/animals/CAnimal.hpp"
#include "game/roles/GoalTable.hpp"
#include "CInputProcessor.hpp"
#include "game/roles/CEventHelper.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/movement/CWalking.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/map/HexDistance.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/CGameType.hpp"
#include "game/CPlayerManager.hpp"
#include "msvc6_stream.h"
#include "game/CGroupMgr.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* states of the thief's logic step (the role's byte +4); the numbers are the case labels of the original */
#define THIEF_STATE_START     7      /* walk: the position moves by the role's offset; the flag 0x20 path runs the walk to the target */
#define THIEF_STATE_WALK      0x0A   /* walk on with the direction of the carry */
#define THIEF_STATE_HALT      0x0E   /* back to the previous position, the base step */
#define THIEF_STATE_IDLE      0x11   /* idle: the carry is cleared */
#define THIEF_STATE_GIVE      0x15   /* the carry is handed over (the half of byte +6) */
#define THIEF_STATE_TARGET    0x16   /* the goal: the object of the role's word +0x14 (the distance and the release) */
#define THIEF_STATE_OBJECT    0x18   /* the object of the role (word at +0x20) */

#define THIEF_WORD26_WAIT     0x12D  /* the settler's word +0x26 values of the wait (0x12D becomes 0x12E when the carry is set) */
#define THIEF_WORD26_CARRY    0x12E

/* original functions still called (their calling convention and stack cleanup as in the disassembly) */

static const char *TakeJobUnknownText() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x0062C068)); } /* "ThiefRole - TakeJob unknown task" */
static const char *LogicUpdateWrongText() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x0062C040)); } /* "Thief role wrong task in LogicUpdate" */

#define THIEF_STATE_MOVING    6      /* the walk back: set by the start and walk states of the logic step */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* the byte or word at an offset of a settler (its fields past ObjectBase's size, ObjectBase is 0x24 bytes) */
template <typename T>
T &At(void *p, int offset)
{
    return *reinterpret_cast<T *>(static_cast<char *>(p) + offset);
}

/* the byte +6 of the role halved as the original does it: the cdq of the original sign-extends eax, so the value is
   (b6 - sign(b6)) >> 1 (the byte +7 minus 1 that the original stores in dl is not subtracted) */
int HalfOfByte6Thief(int b6)
{
    int sign = b6 < 0 ? -1 : 0;
    return (b6 - sign) >> 1;
}

}

/* 0x45D7F0 (thiscall, no arguments; ret 0; returns this) */
CThiefRole *CThiefRole::Construct()
{
    ISelectableSettlerRole::Construct();
    char *s = reinterpret_cast<char *>(this);
    /* the original copies the byte [esp+0x0B] of its own frame into +0x30; no instruction writes that slot, so the value is
       undefined (BUGS.md row 138). The rebuild stores 0. */
    queue.allocator = 0;
    void *sentinel = InitListSentinel(game_new(0x20));
    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(sentinel);
    queue.size = 0;
    *(void **)s = (void *)EXE_ADDRESS(0x005C98C0);
    nextWatchTick = 0;
    carriedAmount = 0;
    return this;
}

/* 0x45D900 (thiscall, one argument: the stream; ret 4; returns this): the loader constructor. Steps, as the original:
   1. ISelectableSettlerRole::Load (0x452CC0). Then the byte +0x30 is copied from the stream argument's stack slot, which
      no instruction of the original writes: its value is the low byte of the stream pointer (BUGS.md row 140; the
      rebuild reads the low byte of the stream's address, the same value).
   2. The list: a sentinel node of 0x20 bytes with self pointers at +0x34, the count +0x38 = 0, the vtable 0x5C98C0.
   3. The version (unsigned) must be 1, else the settler exception (ThrowSettlerLoadError).
   4. The carry +0x40 is a 16-bit value (its low byte).
   5. The count (unsigned). For each entry: the persistence registry reads an object (S4R_PersistenceRegistry_ReadObject),
      the object is cast to CEntityTask (__RTDynamicCast), and a node is inserted after the sentinel with its CEntityTask
      copy at +8; the count +0x38 goes up by one per entry.
   6. The byte +0x0C (queueSkipCount) is a 16-bit value (its low byte). */
CThiefRole &CThiefRole::Load(msvc6::IStream &stream)
{
    ISelectableSettlerRole::Load(stream);
    queue.allocator = (uint8_t)(uintptr_t)&stream; /* bug of the original kept: an unwritten stack byte (BUGS.md row 140) */

    /* the list: a sentinel node that points to itself */
    void *sentinel = InitListSentinel(game_new(0x20));
    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(sentinel);
    queue.size = 0;
    *reinterpret_cast<void **>(this) = (void *)EXE_ADDRESS(0x005C98C0);

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        game::roles::ThrowSettlerLoadError();

    carriedAmount = game::roles::ReadByteField(stream);

    unsigned count = 0;
    stream >> &count;
    for (unsigned i = 0; i < count; ++i) {
        game::tasks::CEntityTask *entity = game::roles::ReadEntityObject(stream);
        queue.PushBack(entity);
    }

    queueSkipCount = game::roles::ReadByteField(stream);
    return *this;
}

/* 0x45DB70 (thiscall, one argument: the settler; ret 4): the queue reset, the same routine as the gardener's
   CGardenerRole::ResetQueue (0x44BA10) with this role's list. The cursor +0x5C of the settler is moved on by the role's
   byte +0x0C (queueSkipCount) entries (the original's do-while: it runs once per count, not for a count of 0). */
void CThiefRole::ResetQueue(game::simulation::ObjectBase *settler)
{
    settler->Reregister();

    if (queue.size != 0) {
        At<uint16_t>(settler, 0x48) = 0xFFFF;   /* the settler's mark word (not named further) */
        MovingOf(settler).taskList = &queue;
    }

    if (MovingOf(settler).taskList != nullptr) {
        MovingOf(settler).task = MovingOf(settler).taskList->sentinel->next;
    } else {
        MovingOf(settler).task = nullptr;
    }

    if (At<uint8_t>(this, 0x0C) != 0) {
        do {
            MovingOf(settler).task = MovingOf(settler).task->next;
        } while (--At<uint8_t>(this, 0x0C) != 0);
    }

    nextWatchTick = 0;
    At<uint8_t>(this, 0x0B) = carriedAmount;   /* the role's entity takes the carry flag */
}

/* 0x45DC90 (thiscall, one argument: the settler; ret 4): the random walk of the stock. When the game tick (the first
   dword of g_pGameType, 0xA326C0) has reached nextWatchTick (unsigned compare), nextWatchTick = tick + 0x452FF0(settler); then the
   settler-role base step 0x458C10 runs. */
void CThiefRole::RandomWalk(game::simulation::ObjectBase *settler)
{
    uint32_t tick = static_cast<uint32_t>(*reinterpret_cast<int *>(game::CGameType::Current()));
    if (tick >= static_cast<uint32_t>(nextWatchTick))
        nextWatchTick = static_cast<int>(static_cast<uint32_t>(WatchAreaInterval(settler)) + tick);
    reinterpret_cast<game::roles::settlers::CShamanRole *>(this)->StepTarget(settler); /* 0x458C10: the settler-role step (slot 6) */
}

/* 0x45D870 (thiscall, no arguments; ret 0) */
uint32_t CThiefRole::Slot0Value() const
{
    return game::roles::settlers::CThiefRole::GlobalSlot0Value();
}

/* 0x45D880 (thiscall, one argument: the flags; ret 4) */
CThiefRole *CThiefRole::ScalarDelete(unsigned flags)
{
    DtorBody();
    if (flags & 1)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x45D8A0 (thiscall, no arguments; ret 0): the destructor body. The vptr is 0x5C98C0 at first; the queue's nodes are unlinked
   (next and prev pointers, next read before the free) and freed, each one lowering the count at queue+8; the sentinel is freed,
   then the queue's sentinel and count are zeroed and ResetBaseVtable (0x452CB0) runs last. */
void CThiefRole::DtorBody()
{
    typedef void (CC_CDECL *FreeFn)(void *);
    const FreeFn freeBlock = reinterpret_cast<FreeFn>(EXE_ADDRESS(0x005AFEF6));
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C98C0));
    game::tasks::EntityTaskNode *const head = queue.sentinel;
    game::tasks::EntityTaskNode *node = *reinterpret_cast<game::tasks::EntityTaskNode **>(head);
    while (node != head) {
        game::tasks::EntityTaskNode *const next = *reinterpret_cast<game::tasks::EntityTaskNode **>(node);
        game::tasks::EntityTaskNode *const prev =
            *reinterpret_cast<game::tasks::EntityTaskNode **>(reinterpret_cast<uint8_t *>(node) + 4);
        *reinterpret_cast<game::tasks::EntityTaskNode **>(prev) = next;
        *reinterpret_cast<game::tasks::EntityTaskNode **>(reinterpret_cast<uint8_t *>(next) + 4) = prev;
        freeBlock(node);
        --queue.size;
        node = next;
    }
    freeBlock(head);
    queue.sentinel = nullptr;
    queue.size = 0;
    ISelectableSettlerRole::ResetBaseVtable();
}

/* 0x45DC10 (thiscall, one argument: the settler; ret 4) */
void *CThiefRole::CreateTask(game::simulation::ObjectBase *settler)
{
    int kind = settler->Player();
    game::movement::CWalking *task = S4R_CWalking_Create(0, kind);
    task->CallSetPosition(-1, 0);
    return task;
}

/* 0x45DBD0 (thiscall, one argument: the event; ret 4) */
void CThiefRole::Assign(game::roles::RoleEvent *ev)
{
    settlerId = (uint16_t)ev->subType;
    ev->flags |= 0x32000;
    reinterpret_cast<game::movement::CWalking *>(ev)->Reregister();
    nextWatchTick = 0;
    carriedAmount = 0;
    entity = 0;
    /* the event's value at +0x18 (beyond the fields of RoleEvent; read as a dword) goes to the role's previous position */
    prevPos = At<int>(ev, 0x18);
}

/* 0x45E160 (thiscall, one argument: the settler; ret 4): the cursor moves on; at the end of the queue the state is 0x11 */
void CThiefRole::QueueStep(game::simulation::ObjectBase *settler)
{
    game::tasks::EntityTaskNode *next = MovingOf(settler).task->next;
    MovingOf(settler).task = next;
    game::tasks::EntityTaskNode *endNode = MovingOf(settler).taskList->sentinel;
    if (next == endNode) {
        state = THIEF_STATE_IDLE;
        return;
    }
    LogicStep(settler);
}

/* 0x45DE70 (thiscall, one argument: the settler; ret 4) */
void CThiefRole::LogicStep(game::simulation::ObjectBase *settler)
{
    if (WalkCheck(settler))
        return;

    uint16_t oldWord26 = MovingOf(settler).gfxJob;
    uint8_t oldByte24 = MovingOf(settler).frame;
    game::roles::ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);
    if (MovingOf(settler).gfxJob == THIEF_WORD26_WAIT && carriedAmount != 0)
        MovingOf(settler).gfxJob = THIEF_WORD26_CARRY;

    switch (state) {
    case THIEF_STATE_START: {
        /* 0x45E054: the walk of the offset; the settler's byte +0x24 keeps its old value unless the word is unchanged
           and the old value reaches the role's byte +7 */
        if (oldWord26 == MovingOf(settler).gfxJob && oldByte24 >= (uint8_t)frames)
            MovingOf(settler).frame = 1;
        else
            MovingOf(settler).frame = oldByte24;
        game::map::MapPosition at(targetPos);
        int newPos = game::map::MapPosition::Pack(at.X() + stepX, at.Y() + stepY);
        targetPos = newPos;
        game::roles::ISettlerRole::WalkSettler(settler, newPos, 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        goalFlags = (int8_t)0x88;
        settler->RegisterForLogicUpdate(1);
        return;
    }

    case THIEF_STATE_WALK: {
        /* 0x45DF7D: a settler with the flag 0x20 walks to the target like the priest's state 7; otherwise the
           carry walk runs while 0x45E4F0 allows it, else the state goes to 0x11 */
        if (settler->HasFlag(ObjectFlags::Bit5)) {
            MovingOf(settler).frame = 1;
            if (stepX > 0 || stepY > 0)
                game::roles::ISettlerRole::SetTargetPos(settler, stepX, stepY);
            game::roles::ISettlerRole::WalkSettler(settler, targetPos, 0);
            state = 6;
            MovingOf(settler).action = game::EntityAction::Walk;
            BaseStep(settler);
            return;
        }
        if (FindCarryCell(settler)) {
            if (oldWord26 != MovingOf(settler).gfxJob || MovingOf(settler).frame >= (uint8_t)frames)
                MovingOf(settler).frame = 1;
            game::map::MapPosition at(targetPos);
            int newPos = game::map::MapPosition::Pack(at.X() + stepX, at.Y() + stepY);
            targetPos = newPos;
            game::roles::ISettlerRole::WalkSettler(settler, newPos, 0x1000);
            state = 6;
            MovingOf(settler).action = game::EntityAction::Walk;
            goalFlags = (int8_t)0x88;
            settler->RegisterForLogicUpdate(1);
            return;
        }
        state = THIEF_STATE_IDLE;
        settler->RegisterForLogicUpdate(1);
        return;
    }

    case THIEF_STATE_HALT: {
        /* 0x45E0B7: back to the previous position, the base step */
        MovingOf(settler).frame = 1;
        game::roles::ISettlerRole::WalkSettler(settler, prevPos, 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    }

    case THIEF_STATE_IDLE: {
        /* 0x45DED6 */
        MovingOf(settler).action = game::EntityAction::None;
        settler->RegisterForLogicUpdate(1);
        return;
    }

    case THIEF_STATE_GIVE: {
        /* 0x45DEEA: the settler's byte +0x24 takes byte +7 minus 1 (dl); the value is the half of byte +6 */
        MovingOf(settler).action = game::EntityAction::InPlace;
        MovingOf(settler).frame = (uint8_t)(frames - 1);
        settler->RegisterForLogicUpdate(HalfOfByte6Thief((int8_t)duration));
        return;
    }

    case THIEF_STATE_TARGET: {
        /* 0x45DF0E: without a target word the release runs (slot 16 with -1); otherwise the distance to the object of
           the word +0x14 goes to the settler's byte +0x44 and the half of byte +6 minus 1 is the walk value */
        if (linkedObjectId == 0) {
            ReleaseVirtual(settler, -1);
            return;
        }
        game::simulation::ObjectBase *obj = CObjectList::Instance()[linkedObjectId];
        int dx = obj->pos.X() - settler->pos.X();
        int dy = obj->pos.Y() - settler->pos.Y();
        MovingOf(settler).heading = game::map::HexDirection(dx, dy);
        MovingOf(settler).action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate(HalfOfByte6Thief((int8_t)duration) - 1);
        return;
    }

    case THIEF_STATE_OBJECT: {
        /* 0x45E0DF: the object of the role (word at +0x20) is told the settler's id (slot 32); no target change */
        uint16_t objId = targetId;
        if (objId == 0)
            return;
        game::simulation::ObjectBase *target = CObjectList::Instance()[objId];
        ((void (CC_THISCALL *)(void *, int))VFUNC(target, OBJECT_VT_STATE))(target, (int)settler->id);
        return;
    }

    default:
        S4R_Trace(TakeJobUnknownText());
        return;
    }
}

/* 0x45DCC0 (thiscall, one argument: the settler; ret 4): the logic update of the states 6 (the walk back), 21 (the carry is
   handed over) and 22 (the goal); every other state logs the message and copies the carry to byte +0x0B. The byte +6 step
   of 21 and 22: byte +6 minus the half of byte +7 is stored, and the result (signed) below the half takes the slot 9 step. */
void CThiefRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    /* byte +6 - (byte +7 >> 1) is stored in byte +6; returns whether the stored value (signed) is below the half */
    auto stepByte6 = [this](int &half) {
        half = static_cast<uint8_t>(frames) >> 1;
        uint8_t stored = static_cast<uint8_t>(duration - half);
        duration = static_cast<int8_t>(stored);
        return static_cast<int>(static_cast<int8_t>(stored)) < half;
    };

    switch (state) {
    case THIEF_STATE_MOVING:   /* 0x45DDDD */
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        entity = carriedAmount;
        return;

    case THIEF_STATE_GIVE: {   /* 0x45DD89 */
        int half = 0;
        if (stepByte6(half)) {
            ReleaseStep(settler);
            entity = carriedAmount;
            return;
        }
        /* the carry is deposited at the settler's position (the same call as the release), the settler's value is half - 1 */
        int x = settler->pos.X();
        int y = settler->pos.Y();
        game::simulation::CPileManager::Instance()->DepositNear(x, y, (int)carriedAmount, 1);
        S4R_ObjectBase_RegisterForLogicUpdate(reinterpret_cast<game::simulation::ObjectBase *>(settler), half - 1);
        carriedAmount = 0;
        entity = carriedAmount;
        return;
    }

    case THIEF_STATE_TARGET: { /* 0x45DCF7 */
        int half = 0;
        if (stepByte6(half)) {
            ReleaseStep(settler);
            entity = carriedAmount;
            return;
        }
        if (linkedObjectId == 0) {
            ReleaseVirtual(settler, -1);
            return;
        }
        game::simulation::ObjectBase *obj = CObjectList::Instance()[linkedObjectId];
        carriedAmount = static_cast<uint8_t>(obj->CallSlot15());                 /* slot 15 (0x3C) of the object */
        static_cast<game::simulation::CPile *>(CObjectList::Instance()[linkedObjectId])->QueueStep((int)MovingOf(settler).id); /* 0x41A8C0 */
        S4R_ObjectBase_RegisterForLogicUpdate(reinterpret_cast<game::simulation::ObjectBase *>(settler), half);
        entity = carriedAmount;
        return;
    }

    default:
        S4R_Trace(LogicUpdateWrongText());
        entity = carriedAmount;
        return;
    }
}

/* 0x45DE00 (slot 8, thiscall, one argument: the settler; ret 4): the settler's walk value (byte +0x24) for the states 22 and
   21. State 22: the value plus the role's word +8 is kept while it is below byte +7; otherwise the value is byte +7 - 1
   (0 when byte +7 is 0). State 21: the value becomes 0 when it does not exceed the role's word +8, else value - word +8
   (low byte). Other states change nothing. */
void CThiefRole::AdjustWalkValue(game::simulation::ObjectBase *settler)
{
    if (state == THIEF_STATE_TARGET) {
        uint32_t limit = static_cast<uint8_t>(frames);
        uint32_t sum = static_cast<uint32_t>(elapsedTicks) + MovingOf(settler).frame;
        if (static_cast<int>(sum) < static_cast<int>(limit)) {
            MovingOf(settler).frame = static_cast<uint8_t>(sum);
            return;
        }
        MovingOf(settler).frame = limit == 0 ? 0 : static_cast<uint8_t>(limit - 1);
        return;
    }
    if (state == THIEF_STATE_GIVE) {
        int value = MovingOf(settler).frame;
        if (value <= static_cast<int>(elapsedTicks))
            MovingOf(settler).frame = 0;
        else
            MovingOf(settler).frame = static_cast<uint8_t>(value - static_cast<uint8_t>(elapsedTicks));
    }
}

/* 0x45E660 (stdcall, two arguments: the settler, the packed position; ret 8). The cell index is y * width + x (the width at
   0x6829A8, y = the high word as signed); the cell's word from 0x681DFC gives the TileRecord. The
   record's owning player is compared with the team table entry (0x8076DC) of the settler's owner (byte +0x20 >> 4). */
bool CThiefRole::CellOfOwnerTeam(game::simulation::ObjectBase *settler, game::map::MapPosition pos)
{
    int width = game::map::Landscape::Get().Size();
    int x = pos.X();
    int y = pos.Y();
    int cell = y * width + x;
    uint16_t record = game::map::Landscape::Get().TileIds()[cell];
    uint32_t owner = settler->Player();
    int team = game::CPlayerManager::Team(owner);
    return static_cast<int>(::game::map::TileRecord::At(record).OwningPlayer()) == team;
}

/* 0x45E4F0 (thiscall, one argument: the settler; ret 4; bool). See the header. The original's `this` is stored at the start
   and used at the end (targetPos at +0x18), so this is a member. */
bool CThiefRole::FindCarryCell(game::simulation::ObjectBase *settler)
{
    const game::map::Landscape &land = game::map::Landscape::Get();
    const int width = land.Size();
    const int px = settler->pos.X();
    const int py = settler->pos.Y();
    const uint32_t settlerPlayer = settler->Player();
    const int settlerTeam = game::CPlayerManager::Team(static_cast<int>(settlerPlayer));
    uint16_t *tiles = land.TileIds();
    uint16_t *objectIds = land.ObjectStore();
    for (uint32_t k = 0; k < 80; ++k) {
        const int8_t *offset = reinterpret_cast<const int8_t *>(EXE_ADDRESS(0x0066E6EDu) + 4u * k);
        const int nx = px + offset[-1];
        const int ny = py + offset[0];
        if (static_cast<uint32_t>(nx) >= static_cast<uint32_t>(width) || static_cast<uint32_t>(ny) >= static_cast<uint32_t>(width)) {
            continue;
        }
        const uint32_t cell = static_cast<uint32_t>(ny) * static_cast<uint32_t>(width) + static_cast<uint32_t>(nx);
        const uint32_t owner = game::map::TileRecord::At(tiles[cell]).OwningPlayer();
        /* a cell of an ally (the same team, another player) is skipped */
        if (owner != settlerPlayer && game::CPlayerManager::Team(static_cast<int>(owner)) == settlerTeam) {
            continue;
        }
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[objectIds[cell]];
        if (obj == nullptr || obj->kind != game::simulation::ObjectKind::Pile) {
            continue;
        }
        auto *pile = static_cast<game::simulation::CPile *>(obj);
        if (owner == settlerPlayer && pile->roleType != game::simulation::PileRoleType::AnyWhere) {
            continue;
        }
        if (pile->HasFlag(game::simulation::ObjectFlags::Marked)) {
            continue;
        }
        const int dist = game::map::HexDistance(px - pile->pos.X(), py - pile->pos.Y());
        if (!pile->HasAvailable(1, dist)) {
            continue;
        }
        pile->AddEntry(static_cast<int>(settler->id), 1, 2);
        targetPos = game::map::MapPosition::Pack(nx, ny);
        return true;
    }
    return false;
}

/* 0x45DC40 (thiscall, two arguments: the settler, the value; ret 8). The base release always gets -1 (the original's
   `push -1`), the value argument is not read. */
bool CThiefRole::Release(game::simulation::ObjectBase *settler, int value)
{
    (void)value;
    if (carriedAmount != 0) {
        int x = settler->pos.X();
        int y = settler->pos.Y();
        game::simulation::CPileManager::Instance()->DepositNear(x, y, (int)carriedAmount, 1);
        carriedAmount = 0;
    }
    ReleaseBase(settler, -1);
    return false;
}

/* 0x45DA60 (thiscall, one argument: the stream; ret 4). Steps as the original: 1. the base dump 0x452D30
   (ISelectableSettlerRole::Dump, called directly); 2. ' ' 1 ' '; 3. ' ' the carry (byte +0x40, as int) ' '; 4. ' ' the queue's
   size (unsigned) ' '; 5. each queue entry gets its virtual slot 1 with the stream; 6. ' ' the index of the owner's cursor
   (a byte, as int) ' '. Step 6 is the search of the owner's cursor (MovingEntity task, +0x5C; the owner is CObjectList[settlerId])
   in the queue, as in CGeologistRole::Dump: 0 when the list or the size at the start is empty, and 0 when it is not below the
   size. */
void CThiefRole::Dump(msvc6::OStream &stream)
{
    ISelectableSettlerRole::Dump(stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<int>(carriedAmount) << ' ';
    const uint32_t startSize = queue.size;
    stream << ' ' << startSize << ' ';
    game::tasks::EntityTaskNode *sentinel = queue.sentinel;
    for (game::tasks::EntityTaskNode *node = sentinel->next; node != sentinel; node = node->next) {
        game::tasks::CEntityTask *task = &node->record;
        task->CallWrite(stream);
    }

    uint8_t index = 0; /* the byte of the original (inc cl wraps at 256) */
    if (startSize != 0 && sentinel->next != sentinel) {
        game::simulation::ObjectBase *owner = CObjectList::Instance()[settlerId];
        game::tasks::EntityTaskNode *cursor = MovingOf(owner).task;
        game::tasks::EntityTaskNode *node = sentinel->next;
        do {
            if (node == cursor)
                break;
            node = node->next;
            ++index;
        } while (node != sentinel);
    }
    if (static_cast<uint32_t>(index) >= queue.size)
        index = 0;
    stream << ' ' << static_cast<int>(index) << ' ';
}

}
}
}

CC_THISCALL void S4R_CThiefRole_Dump(game::roles::settlers::CThiefRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::settlers::CThiefRole *S4R_CThiefRole_Construct(game::roles::settlers::CThiefRole *self)
{
    return self->Construct();
}

/* hook entry: 0x45D900 (thiscall, one argument: the stream; ret 4); returns the role */
void *CC_THISCALL S4R_CThiefRole_Load(game::roles::settlers::CThiefRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL void S4R_CThiefRole_ResetQueue(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    self->ResetQueue(settler);
}

CC_THISCALL void S4R_CThiefRole_RandomWalk(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    self->RandomWalk(settler);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_THISCALL void S4R_CThiefRole_LogicUpdate(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_THISCALL void S4R_CThiefRole_AdjustWalkValue(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    self->AdjustWalkValue(settler);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_STDCALL bool S4R_CThiefRole_CellOfOwnerTeam(game::simulation::ObjectBase *settler, uint32_t pos)
{
    bool result = game::roles::settlers::CThiefRole::CellOfOwnerTeam(settler, game::map::MapPosition(pos));
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
    return result;
}

CC_THISCALL bool S4R_CThiefRole_FindCarryCell(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    const bool result = self->FindCarryCell(settler);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
    return result;
}

CC_THISCALL int S4R_CThiefRole_RoleId(game::roles::settlers::CThiefRole *self)
{
    return self->RoleId();
}

CC_THISCALL uint32_t S4R_CThiefRole_Slot0Value(game::roles::settlers::CThiefRole *self)
{
    return self->Slot0Value();
}

CC_THISCALL game::roles::settlers::CThiefRole *S4R_CThiefRole_ScalarDelete(game::roles::settlers::CThiefRole *self, unsigned flags)
{
    return self->ScalarDelete(flags);
}

/* the thunk of CThiefRole::DtorBody (0x45D8A0): the original ends in a plain ret */
CC_THISCALL void S4R_CThiefRole_DtorBody(game::roles::settlers::CThiefRole *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void *S4R_CThiefRole_CreateTask(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    return self->CreateTask(settler);
}

CC_THISCALL void S4R_CThiefRole_Assign(game::roles::settlers::CThiefRole *self, game::roles::RoleEvent *ev)
{
    self->Assign(ev);
}

CC_THISCALL void S4R_CThiefRole_QueueStep(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
}

CC_THISCALL void S4R_CThiefRole_LogicStep(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
}

CC_THISCALL bool S4R_CThiefRole_Release(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler, int value)
{
    return self->Release(settler, value);
}

namespace game {
namespace roles {
namespace settlers {
namespace {

/* the original helpers the handler calls (their addresses are the originals') */

/* 0x452E80 (thiscall, the settler and the event; ret 8): true when the helper takes the event (its al is not zero) */
bool TakenByHelper(CThiefRole *self, game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    return game::roles::CEventHelper::Take(static_cast<game::roles::ISettlerRole *>(self), settler, ev); /* 0x452E80, rebuilt in game/roles/CEventHelper.cpp */
}

/* 0x526010 (cdecl, the settler; ret 0): the settler's walk registration */
void ReregisterWalk(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
}

/* 0x455660 (thiscall on the settler manager, three arguments: the settler's id, x, y; ret 0xC): the report of the call event */
void ReportCall(uint16_t id, int x, int y)
{
    game::simulation::CSettlers::Instance().Report(id, x, y); /* 0x455660, rebuilt in game/simulation/CSettlers.cpp */
}

/* 0x4AF230 (thiscall on the selection object, one argument: the settler's id; ret 4) */
void TailCall(uint16_t id)
{
    game::CInputProcessor::Instance().RemoveId(id); /* 0x4AF230, rebuilt in CInputProcessor_Selection.cpp */
}

/* the AI manager's virtual call at slot 0x2C (11): (event type, owner, the settler's id, the value); the original pushes
   the value first, so it is the fourth argument */
void AIEvent(int type, unsigned owner, uint16_t id, uint32_t value)
{
    game::ai::CAIMain *ai = game::ai::CAIMain::Current();
    ai->CallEvent(static_cast<uint32_t>(type), static_cast<int32_t>(owner), static_cast<int32_t>(id), static_cast<int32_t>(value));
}

/* the goal of the settler of its own kind (the low nibble of byte +0x20) with the word: the tail of the cases */
void SendGoal(game::simulation::ObjectBase *settler, unsigned word)
{
    game::roles::GoalTable::Send(settler, settler->Race(), static_cast<uint16_t>(word));
}

unsigned OwnerOf(const game::simulation::ObjectBase *settler)
{
    return settler->Player();
}

/* the event type 9: the settler's task by the manager (0x470C70 with 1) */
void CaseType9(game::simulation::ObjectBase *settler)
{
    settler->RegisterForLogicUpdate(1);
}

/* any other event (the default of the jump table, 0x45E48F): logged unless the settler's flag 0x20000000 is set */
void UnknownEvent(game::simulation::ObjectBase *settler, uint32_t type)
{
    if (settler->HasFlag(ObjectFlags::OnUpdateList)) {
        return;
    }
    S4R_Trace("ConvertEventIntoGoal ThiefRole - unknown event %u", type);
    settler->RegisterForLogicUpdate(1);
}

}

/* 0x45E1B8 (event type 17, the sub-type 0xD only): the thief takes the cell of its owner team (or the first one) */
void CThiefRole_Event17(CThiefRole *self, game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    if (ev->subType != 0xD) {
        return;
    }
    if (self->linkedObjectId != 0) {
        self->ReleaseVirtual(settler, -1);
    }
    if (TakenByHelper(self, settler, ev)) {
        return;
    }
    uint32_t objectId = ev->objectId;
    const game::map::MapPosition entity(static_cast<int>(ev->entity));
    if (CThiefRole::CellOfOwnerTeam(settler, settler->pos)) {
        self->prevPos = settler->pos;
    } else if (self->prevPos == 0) {
        self->prevPos = settler->pos;
    }
    self->targetPos = entity;
    if ((objectId & 4) != 0) {
        SendGoal(settler, self->carriedAmount != 0 ? 0xE3 : 0xE4);
        return;
    }
    if (CThiefRole::CellOfOwnerTeam(settler, entity)) {
        if (self->carriedAmount != 0) {
            SendGoal(settler, 0xE2);
            return;
        }
    } else if (self->carriedAmount != 0) {
        game::simulation::CPileManager::Instance()->DepositNear(settler->pos.X(), settler->pos.Y(), self->carriedAmount, 1);
        self->carriedAmount = 0;
    }
    SendGoal(settler, 0xE1);
}

/* 0x45E3FE (event type 25): the report of the call, the registration of the walk, the settler's own goal */
void CThiefRole_Event25(CThiefRole *self, game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    ReportCall(settler->id, static_cast<int>(ev->entity & 0xFFFF), static_cast<int>(ev->entity) >> 16);
    ReregisterWalk(settler);
    settler->RemoveFlag(ObjectFlags::Held);
    settler->AddFlag(ObjectFlags::Visible | ObjectFlags::Selectable);
    game::roles::GoalTable::SendOwnGoal(settler);
    AIEvent(0x15, OwnerOf(settler), settler->id, self->targetId);
}

/* 0x45E450 (event type 7): the settler's own goal, then the AI event with the event's object */
void CThiefRole_Event7(CThiefRole *self, game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    settler->RemoveFlag(ObjectFlags::Held);
    settler->AddFlag(ObjectFlags::Selectable);
    game::roles::GoalTable::SendOwnGoal(settler);
    AIEvent(0x15, OwnerOf(settler), settler->id, ev->objectId);
}

/* 0x45E2BD (event type 24): the object of the event answers the goal of the settler; the role takes its target */
void CThiefRole_Event24(CThiefRole *self, game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    const game::RaceKind kind = settler->Race();
    uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->type);
    game::simulation::ObjectBase *obj = CObjectList::Instance()[ev->objectId];
    int result = ((int(CC_THISCALL *)(void *, int, int))VFUNC(obj, 35))(obj, static_cast<uint8_t>(settler->kind), settler->id);
    if (result == 0 || settler->HasNoFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25)) {
        settler->AddFlag(ObjectFlags::Selectable);
        SendGoal(settler, settler->type);
        return;
    }
    self->SetTarget(settler, result);
    ((void(CC_THISCALL *)(void *, int))VFUNC(obj, 41))(obj, settler->id);
    settler->RemoveFlag(ObjectFlags::Selected | ObjectFlags::Selectable);
    ::CGroupMgr *mgr = ::CGroupMgr::Current();
    mgr->CallProcessTable(static_cast<uint32_t>(settler->id));
    uint16_t goalWord = game::roles::GoalTable::Word(entry, 0);
    game::roles::GoalTable::Send(settler, kind, goalWord);
    unsigned owner = OwnerOf(settler);
    if (static_cast<int>(owner) == game::CPlayerManager::LocalPlayer()) {
        TailCall(settler->id);
    }
    AIEvent(0x12, owner, settler->id, self->targetId);
}

}
}
}

/* 0x45E190 (thiscall, the settler and the event; ret 8): the handler of the thief's goal events. The jump table is on the
   event type (7, 9, 17, 24, 25); the other types go to UnknownEvent. */
void game::roles::settlers::CThiefRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    /* the case of each event type 7..25 (index = type - 7): 0 type 7, 1 type 9, 2 type 17, 3 type 24, 4 type 25, 5 other */
    static const uint8_t kEventCase[19] = {0, 5, 1, 5, 5, 5, 5, 5, 5, 5, 2, 5, 5, 5, 5, 5, 5, 3, 4};
    uint32_t type = ev->type;
    uint32_t index = type - 7;
    if (index > 0x12) {
        UnknownEvent(settler, type);
        return;
    }
    switch (kEventCase[index]) {
    case 0:
        game::roles::settlers::CThiefRole_Event7(this, settler, ev);
        break;
    case 1:
        CaseType9(settler);
        break;
    case 2:
        game::roles::settlers::CThiefRole_Event17(this, settler, ev);
        break;
    case 3:
        game::roles::settlers::CThiefRole_Event24(this, settler, ev);
        break;
    case 4:
        game::roles::settlers::CThiefRole_Event25(this, settler, ev);
        break;
    default:
        UnknownEvent(settler, type);
        break;
    }
}

CC_THISCALL void S4R_CThiefRole_HandleEvent(game::roles::settlers::CThiefRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

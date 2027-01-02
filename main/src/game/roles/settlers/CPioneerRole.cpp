/**
 * @file CPioneerRole.cpp
 * @brief CPioneerRole (RTTI, vtable 0x5C7CB0, role id 0xB = PIONEER; the forester's role), derived from ISelectableSettlerRole
 * @details
 *   `src/game/roles/settlers/CPioneerRole.cpp` (with `CPioneerRole.hpp`)
 *   Construct (0x450DA0: ISelectableSettlerRole::Construct, the byte +0x40 (undefined in the original, stored as 0; BUGS.md row 138), the list sentinel at +0x44, dwords +0x30 and +0x34 = -1, +0x38, +0x3C, +0x48, +0x18 = 0; hooked). Its stream constructor Load (0x450F80: ISelectableSettlerRole::Load first, the byte +0x40 from the stale stream slot (BUGS.md row 140), the list sentinel, the vtable, the version 1 check, the ints +0x30 to +0x3C, the entries via `ReadEntityObject` and `EntityTaskList::PushBack`, queueSkipCount; hooked). Not rebuilt: the EH cleanup frame of 0x450F80 (0x5B35E3). Original: LogicUpdate and HandleEvent are rebuilt earlier (0x4513E0, 0x451650 are hooked). Checked: checkrets 2158 hooks, 0 mismatches; seed trace dark-test (`1-dark-test.map`) 6/6 IDENTICAL with the hook skipped and on. The loader is not run in any test.
 */

/* CPioneerRole.cpp - CPioneerRole (CPioneerRole.hpp): 0x450DA0 (Construct), 0x4513E0 (LogicUpdate) and 0x451650 (HandleEvent) */
#include "game/cheats/Menuman.hpp"
#include "game/movement/WalkTables.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/net/CNetGame.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CPioneerRole.hpp"
#include "game/roles/settlers/SettlerHelpers.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/roles/CEventHelper.hpp"
#include "CInputProcessor.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/map/Landscape.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/map/CTiling.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/MapCell.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CGroupMgr.hpp"
#include "game/objects/CVehicle.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* states of the role (its byte at +0x04). The numbers are the case labels of the original; the names are guesses. */
#define PIONEER_STATE_START  7      /* start of a work walk: walk to the stored position */
#define PIONEER_STATE_MOVE   0x0A   /* walk on, with the flag from the settler */
#define PIONEER_STATE_MOVE2  0x25   /* walk on, flag 0x2000 */
#define PIONEER_STATE_CHECK  0x0D   /* check of the walk, counts the steps */
#define PIONEER_STATE_DONE   0x10   /* finished: the job goes to the manager with the role's byte at +6 */
#define PIONEER_STATE_IDLE   0x11   /* idle: back to the manager with 1 */
#define PIONEER_STATE_OBJECT 0x18   /* the object of the role (word at +0x20) */
#define PIONEER_STATE_FIND   0x1F   /* search for a place at the settler's position */

/* event types of the role (the event's +0x04) */
#define PIONEER_EVENT_TARGET 7      /* the event sets the settler's 0x2000 flag and the GUI event 0x15 */
#define PIONEER_EVENT_STOP   9      /* the event sets the settler's 0x2000 flag and the role's slot 16 */
#define PIONEER_EVENT_WORK   0x11   /* the work place (x, y at the event's value) */
#define PIONEER_EVENT_GOAL   0x18   /* the goal of an object (object id at +0x0C) */
#define PIONEER_EVENT_CALL   0x19   /* the call of the settler: the 0x455660 report and the GUI event 0x15 */

namespace game {
namespace roles {
namespace settlers {

/* 0x450DA0 (thiscall, no arguments; ret 0; returns this) */
CPioneerRole *CPioneerRole::Construct()
{
    ISelectableSettlerRole::Construct();
    /* the original copies the byte [esp+0x0B] of its frame into +0x40; no instruction writes that slot, so the value is
       undefined (BUGS.md row 138). The rebuild stores 0. */
    queue.allocator = 0;
    void *sentinel = InitListSentinel(game_new(0x20));
    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(sentinel);
    queue.size = 0;
    workPlaceX = -1;
    workPlaceY = -1;
    checkRounds = 0;
    spiralBase = 0;
    targetPos = game::map::MapPosition(0);
    return this;
}

/* 0x450F80 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor (the save load). The byte +0x40
   is copied from the stale stream slot (BUGS.md row 140). The four ints come before the entry count, unlike the gardener and
   the geologist. The EH cleanup frame of the original (0x5B35E3) is not rebuilt: it frees a partly read list when a read throws. */
CPioneerRole &CPioneerRole::Load(io::stream::TextReader &stream)
{
    ISelectableSettlerRole::Load(stream);
    queue.allocator = (uint8_t)(uintptr_t)&stream; /* bug of the original kept (BUGS.md row 140) */

    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(InitListSentinel(game_new(0x20)));
    queue.size = 0;

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        game::roles::ThrowSettlerLoadError();

    stream >> &workPlaceX;
    stream >> &workPlaceY;
    stream >> &checkRounds;
    stream >> &spiralBase;

    unsigned count = 0;
    stream >> &count;
    for (unsigned i = 0; i < count; ++i) {
        game::tasks::CEntityTask *entity = game::roles::ReadEntityObject(stream);
        queue.PushBack(entity);
    }

    queueSkipCount = game::roles::ReadByteField(stream);
    return *this;
}

namespace {

/* the cell mark of the role's position is released and the position cleared (the original's `if (pos) {...}`) */
void ReleaseRolePos(CPioneerRole *self)
{
    if (self->targetPos != 0) {
        game::map::MapPosition at(self->targetPos);
        unsigned x = at.X();
        int y = at.Y();
        uint8_t *cell = game::map::Landscape::Get().CellFlags() + (unsigned)((game::map::Landscape::Get().Size()) * y) + x;
        *cell &= ROLE_CELL_BIT_RELEASE;
        self->targetPos = 0;
    }
}

}

/* 0x451BA0 (ecx not read; stack arguments x, y, the settler, the flag; ret 0x10; bool in al). The mask of the cell flags is
   0xB9 with the flag, else 0x99. The settler's own cell must be inside the map (unsigned compares), else false. */
bool CPioneerRole::CellCheck(int x, int y, game::simulation::ObjectBase *settler, int flag)
{
    const uint8_t mask = static_cast<uint8_t>(static_cast<uint8_t>(flag) != 0 ? 0xB9 : 0x99);
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const int sx = settler->pos.X();
    const int sy = settler->pos.Y();
    if (!(static_cast<uint32_t>(sx) < width && static_cast<uint32_t>(sy) < width))
        return false;

    const int idxA = y * static_cast<int>(width) + x;
    const int idxB = sy * static_cast<int>(width) + sx;
    const uint16_t tileA = game::map::Landscape::Get().TileIds()[idxA];
    const uint16_t tileB = game::map::Landscape::Get().TileIds()[idxB];
    if (game::map::TileRecord::At(tileA).Sector() != game::map::TileRecord::At(tileB).Sector())
        return false;
    if ((game::map::Landscape::Get().CellFlags()[idxA] & mask) != 0)
        return false;
    if (game::map::Landscape::Get().CellWords()[idxA] != 0 && static_cast<uint8_t>(flag) != 0)
        return false;

    const uint32_t owner = game::map::TileRecord::At(tileA).OwningPlayer();
    if (owner == 0)
        return true;
    if (game::CPlayerManager::Team(static_cast<int>(owner)) == game::CPlayerManager::Team(static_cast<int>(settler->Player())))
        return false;
    return ((game::map::Landscape::Get().Cells()[idxA].word2 >> 15) & 1) != 0;
}

/* 0x451990 (thiscall, one argument: the settler; ret 4; bool in al). Scores the candidates of the 32 pairs from spiralBase on.
   QUIRK kept: a candidate outside the map makes the whole search return false at once (the original's early exit), so the
   later pairs are not tried. The loop stops after more than 16 accepted candidates. */
bool CPioneerRole::FindWorkCell(game::simulation::ObjectBase *settler)
{
    const int width = game::map::Landscape::Get().Size();
    const uint32_t uWidth = static_cast<uint32_t>(width);
    const int sx = settler->pos.X();
    const int sy = settler->pos.Y();
    const uint16_t sector0 = game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[sy * width + sx]).Sector();
    const int8_t *pairs = game::movement::WalkTables::Spiral();

    uint32_t bestCost = 0xFFFFFFFFu;
    int bestX = -1;
    int bestY = -1;
    int accepted = 0;
    for (int i = spiralBase; i < spiralBase + 0x20; ++i) {
        const int xx = sx + pairs[4 * i];
        const int yy = sy + pairs[4 * i + 1];
        if (!(static_cast<uint32_t>(yy) < uWidth && static_cast<uint32_t>(xx) < uWidth))
            return false;

        const uint16_t sector = game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[yy * width + xx]).Sector();
        if (sector == sector0 && CellCheck(xx, yy, settler, 1)) {
            ++accepted;
            /* the cost: 3 * S + R, the squares wrap at 32 bits as the original's imul does */
            const uint32_t settlerDeltaY = static_cast<uint32_t>(yy - sy);
            const uint32_t settlerSkew = static_cast<uint32_t>(2 * (xx - sx) - (yy - sy));
            const uint32_t sq1 = 87u * settlerDeltaY;
            const uint32_t sq2 = 50u * settlerSkew;
            const uint32_t sTerm = sq1 * sq1 + sq2 * sq2;
            const uint32_t workDeltaY = static_cast<uint32_t>(yy - workPlaceY);
            const uint32_t workSkew = static_cast<uint32_t>(2 * (xx - workPlaceX) - (yy - workPlaceY));
            const uint32_t rq1 = 87u * workDeltaY;
            const uint32_t rq2 = 50u * workSkew;
            const uint32_t rTerm = rq1 * rq1 + rq2 * rq2;
            const uint32_t cost = 3u * sTerm + rTerm;
            if (cost < bestCost) {
                bestCost = cost;
                bestX = xx;
                bestY = yy;
            }
        }
        if (accepted > 16)
            break;
    }

    if (bestX == -1)
        return false;
    game::map::Landscape::Get().CellFlags()[bestY * width + bestX] |= 0x20;
    targetPos = game::map::MapPosition::Pack(bestX, bestY);
    checkRounds = 0;
    spiralBase = spiralBase % 6;
    return true;
}

/* 0x4513E0 (thiscall, one argument: the settler; ret 4) */
void CPioneerRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    bool bl = settler->HasFlag(ObjectFlags::SettlerTask);   /* a goal of the event 0x18 */
    settler->RemoveFlag(ObjectFlags::SettlerTask);

    if (WalkCheck(settler))
        return;
    game::roles::ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);

    int st = (int8_t)state;
    if ((unsigned)(st - 7) > 0x1E)
        return;

    switch (st) {
    case PIONEER_STATE_START:
        MovingOf(settler).frame = 1;
        if (stepX > 0 || stepY > 0)
            game::roles::ISettlerRole::SetTargetPos(settler, (int)stepX, (int)stepY);
        game::roles::ISettlerRole::WalkSettler(settler, targetPos, 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;

    case PIONEER_STATE_MOVE:
    case PIONEER_STATE_MOVE2:
        MovingOf(settler).frame = 1;
        bl = bl || (st == PIONEER_STATE_MOVE2);
        game::roles::ISettlerRole::WalkSettler(settler, targetPos, bl ? static_cast<int>(Bits(ObjectFlags::SettlerGoal)) : 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;

    case PIONEER_STATE_CHECK:
        if (FindWorkCell(settler)) {
            ReleaseStep(settler);
            return;
        }
        spiralBase += 0x20;
        checkRounds += 1;
        if (checkRounds <= 0x1C)
            settler->RegisterForLogicUpdate(1);
        else
            game::roles::GoalTable::SendOwnGoal(settler);
        return;

    case PIONEER_STATE_DONE:
        MovingOf(settler).action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate((int8_t)duration);
        return;

    case PIONEER_STATE_IDLE:
        MovingOf(settler).action = game::EntityAction::None;
        settler->RegisterForLogicUpdate(1);
        return;

    case PIONEER_STATE_OBJECT: {
        if (targetId == 0)
            return;
        game::simulation::ObjectBase *obj = CObjectList::Instance()[targetId];
        static_cast<game::simulation::CVehicle *>(obj)->VirtualSlot32(settler->id); /* slot 32 */
        return;
    }

    case PIONEER_STATE_FIND: {
        int p = settler->pos;   /* the settler's position (edi), not the role's */
        if (CellCheck(p & 0xFFFF, p >> 16, settler, 0)) {
            MovingOf(settler).action = game::EntityAction::InPlace;
            settler->RegisterForLogicUpdate((int8_t)duration);
            return;
        }
        ReleaseRolePos(this);
        /* the settler's list entry at +0x5C is popped */
        MovingOf(settler).task = MovingOf(settler).task->next;
        ReleaseStep(settler);
        return;
    }

    default:
        return;
    }
}

/* 0x451650 (thiscall, two arguments: the settler, the event; ret 8) */
void CPioneerRole::HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    const game::RaceKind kind = settler->Race();
    unsigned word0C = settler->type;

    switch (ev->type) {
    case PIONEER_EVENT_TARGET:
        settler->RemoveFlag(ObjectFlags::Held);
        settler->AddFlag(ObjectFlags::SettlerGoal);
        game::roles::GoalTable::SendOwnGoal(settler);
        NotifyGui(0x15, (int)settler->Player(), (int)settler->id, (int)ev->objectId);
        return;

    case PIONEER_EVENT_STOP:
        settler->AddFlag(ObjectFlags::SettlerGoal);
        ReleaseVirtual(settler, (int)ev->entity);
        return;

    case PIONEER_EVENT_WORK: {
        ReleaseRolePos(this);
        if (ev->subType != 0xD)
            return;
        if (game::roles::CEventHelper::Take(reinterpret_cast<game::roles::ISettlerRole *>(this), settler, ev))
            return;
        unsigned packedPosition = ev->entity;
        unsigned x = packedPosition & 0xFFFF;
        int y = (int)packedPosition >> 16;
        int mode;
        bool workOrder = (ev->objectId & 4) == 0;
#if S4R_NON_ORIGINAL_CHEATS
        if (game::cheats::Menuman::IsMenuman(*settler)) /* not in the original: the menuman only walks */
            workOrder = false;
#endif
        if (workOrder) {
            checkRounds = 0;
            spiralBase = 0;
            workPlaceX = (int)x;
            workPlaceY = y;
            mode = 0xC0;
        } else {
            mode = 0xC1;
        }
        game::roles::ISettlerRole::SetTargetPos(settler, (int)x, y);
        GoalTable::Send(settler, kind, (uint16_t)mode);
        return;
    }

    case PIONEER_EVENT_GOAL: {
        game::simulation::ObjectBase *target = CObjectList::Instance()[ev->objectId];
        game::roles::SettlerTypeEntry *entry = GoalTable::Entry(kind, word0C);
        int r = static_cast<int>(static_cast<game::simulation::CVehicle *>(target)->VirtualSlot35(static_cast<unsigned>(settler->kind), settler->id));
        if (r != 0 && target->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25)) {
            SetTarget(settler, r);
            settler->AddFlag(ObjectFlags::SettlerTask);
            GoalTable::Send(settler, kind, GoalTable::Word(entry, 0));
            if (((int)settler->Player()) == game::CPlayerManager::LocalPlayer())
                game::CInputProcessor::Instance().RemoveId((int)settler->id);
            static_cast<game::simulation::CVehicle *>(target)->VirtualAppendOwnIdNode(settler->id);
            settler->RemoveFlag(ObjectFlags::Selected | ObjectFlags::Selectable);   /* clears 0x200 and 0x2000 (the original's `and ..., 0xFFFFDDFF`) */
            ::CGroupMgr::Current()->CallProcessTable((int)settler->id);
            NotifyGui(0x12, (int)settler->Player(), (int)settler->id, (int)targetId);
            return;
        }
        /* no object: the goal is the settler's own word at +0x0C */
        settler->AddFlag(ObjectFlags::SettlerGoal);
        GoalTable::Send(settler, kind, (uint16_t)word0C);
        return;
    }

    case PIONEER_EVENT_CALL: {
        unsigned packedPosition = ev->entity;
        game::simulation::CSettlers::Instance().Report((int)settler->id, (int)(packedPosition & 0xFFFF), (int)packedPosition >> 16);
        settler->Reregister();
        settler->RemoveFlag(ObjectFlags::Held);
        settler->AddFlag(ObjectFlags::Visible | ObjectFlags::Selectable);
        game::roles::GoalTable::SendOwnGoal(settler);
        NotifyGui(0x15, (int)settler->Player(), (int)settler->id, (int)targetId);
        return;
    }

    default:
        if (settler->HasNoFlag(ObjectFlags::EventHandled))
            settler->RegisterForLogicUpdate(1);
        return;
    }
}

/* 0x4510F0 (thiscall, one argument: the stream; ret 4). Steps as the original: 1. the base dump 0x452D30
   (ISelectableSettlerRole::Dump, called directly); 2. ' ' 1 ' '; 3. ' ' dword +0x30, ' ' dword +0x34, ' ' dword +0x38 and
   ' ' dword +0x3C (each as int); 4. ' ' the queue's size (+0x48, unsigned) ' '; 5. each queue entry (the list at +0x44) gets
   its virtual slot 1 with the stream; 6. ' ' the index of the owner's cursor (a byte) ' ', as int.
   Step 6 is the search of the owner's cursor (MovingEntity task, +0x5C; the owner is CObjectList[settlerId]) in the queue, as
   in CGeologistRole::Dump: the index is 0 when the list or the size at the start is empty, and 0 when it is not below the
   size. */
void CPioneerRole::Dump(io::stream::TextWriter &stream)
{
    ISelectableSettlerRole::Dump(stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << workPlaceX << ' ';
    stream << ' ' << workPlaceY << ' ';
    stream << ' ' << checkRounds << ' ';
    stream << ' ' << spiralBase << ' ';
    const uint32_t startSize = queue.size;
    stream << ' ' << startSize << ' ';
    game::tasks::EntityTaskNode *sentinel = queue.sentinel;
    for (game::tasks::EntityTaskNode *node = sentinel->next; node != sentinel; node = node->next) {
        game::tasks::CEntityTask *task = &node->record;
        task->Write(stream);
    }

    uint8_t index = 0; /* the byte of the original (inc cl wraps at 256) */
    if (startSize != 0 && sentinel->next != sentinel) {
        game::simulation::ObjectBase *owner = game::simulation::CObjectList::Instance()[settlerId];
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

CC_THISCALL void S4R_CPioneerRole_Dump(game::roles::settlers::CPioneerRole *self, void *stream)
{
    self->Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::settlers::CPioneerRole *S4R_CPioneerRole_Construct(game::roles::settlers::CPioneerRole *self)
{
    return (::new (self) game::roles::settlers::CPioneerRole(game::roles::ISettlerRole::Created{}));
}

void *CC_THISCALL S4R_CPioneerRole_Load(game::roles::settlers::CPioneerRole *self, void *stream)
{
    (::new (self) game::roles::settlers::CPioneerRole)->Load(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL bool S4R_CPioneerRole_FindWorkCell(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler)
{
    const bool found = self->FindWorkCell(settler);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return found;
}

CC_THISCALL bool S4R_CPioneerRole_CellCheck(void * /* ecx, not read */, int x, int y, game::simulation::ObjectBase *settler, int flag)
{
    const bool ok = game::roles::settlers::CPioneerRole::CellCheck(x, y, settler, flag);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0x10 of this function */
    return ok;
}

CC_THISCALL void S4R_CPioneerRole_LogicUpdate(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
}

CC_THISCALL void S4R_CPioneerRole_HandleEvent(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
}

/* 0x450E20 (thiscall, no arguments; ret 0; virtual slot 18): returns the constant 11 */
int32_t game::roles::settlers::CPioneerRole::ReturnEleven()
{
    return 11;
}

int32_t CC_THISCALL S4R_CPioneerRole_ReturnEleven(game::roles::settlers::CPioneerRole *self)
{
    const int32_t result = self->ReturnEleven();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x450E30 (thiscall, no arguments; ret 0; virtual slot 0): the global at 0x629FC4 */
int32_t game::roles::settlers::CPioneerRole::ReturnGlobal629FC4()
{
    return game::roles::settlers::CPioneerRole::GlobalReturned();
}

int32_t CC_THISCALL S4R_CPioneerRole_ReturnGlobal629FC4(game::roles::settlers::CPioneerRole *self)
{
    const int32_t result = self->ReturnGlobal629FC4();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4512B0 (virtual slot 11; thiscall, one argument; ret 4): the settler's id to settlerId, the flags 0x32000 into its field14, then the registration */
void game::roles::settlers::CPioneerRole::PrepareWalk(game::simulation::ObjectBase *settler)
{
    settlerId = settler->id;
    static_cast<game::simulation::MovingEntity *>(settler)->AddFlag(ObjectFlags::Selectable | ObjectFlags::Bit16 | ObjectFlags::Bit17);
    reinterpret_cast<game::movement::CWalking *>(settler)->Reregister(); /* 0x526010 */
}

void CC_THISCALL S4R_CPioneerRole_PrepareWalk(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler)
{
    self->PrepareWalk(settler);
    S4R_NO_TAIL_JUMP();
}

/* 0x451250 (thiscall, one argument: the walker; ret 4; virtual slot 3): the cdecl registration (0x526010) of the walker,
   then, when this role's dword +0x48 is nonzero, the walker's word +0x48 = 0xFFFF and its dword +0x58 = this + 0x40. The
   walker's +0x5C gets the dword at the address stored in the node that +0x58 points to (the node's +4 pointer), or 0 when
   +0x58 is 0. Last, that step is repeated as many times as the byte +0xC of this role, the byte is counted down to 0 and the
   walker's +0x5C is set to the dword at its own value on each step. The name is a guess: the meaning of the fields is not
   known. */
void game::roles::settlers::CPioneerRole::ReregisterAndPopQueue(game::simulation::ObjectBase *walker)
{
    game::simulation::MovingEntity *const entity = static_cast<game::simulation::MovingEntity *>(walker);
    reinterpret_cast<game::movement::CWalking *>(walker)->Reregister(); /* 0x526010 */
    if (queue.size != 0) {
        entity->word48 = 0xFFFFu;
        entity->taskList = &queue;
    }
    game::tasks::EntityTaskList *const head = entity->taskList;
    game::tasks::EntityTaskNode *first = nullptr;
    if (head != nullptr)
        first = head->sentinel->next;
    entity->task = first;
    while (queueSkipCount != 0) {
        entity->task = entity->task->next;
        queueSkipCount = static_cast<uint8_t>(queueSkipCount - 1u);
    }
}

/* 0x451250: thunk to CPioneerRole::ReregisterAndPopQueue (thiscall, ret 4) */
void CC_THISCALL S4R_CPioneerRole_ReregisterAndPopQueue(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *walker)
{
    self->ReregisterAndPopQueue(walker);
    S4R_NO_TAIL_JUMP();
}

/* 0x451600 (virtual slot 9; thiscall, one argument: the settler; ret 4): the step after a release (see the header). Its listing
   is the same as the geologist's 0x44D1B0 (CGeologistRole::ReleaseStep); the sentinel is read before the queue ref is tested. */
void game::roles::settlers::CPioneerRole::ReleaseStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    mover.task = mover.task->next;
    game::tasks::EntityTaskList *record = mover.taskList;
    game::tasks::EntityTaskNode *sentinel = record->sentinel;
    if (mover.task == sentinel)
        mover.task = (record != nullptr) ? sentinel->next : nullptr;
    LogicStep(settler);
}

/* 0x451600: thunk to CPioneerRole::ReleaseStep (thiscall, ret 4) */
void CC_THISCALL S4R_CPioneerRole_ReleaseStep(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler)
{
    self->ReleaseStep(settler);
    S4R_NO_TAIL_JUMP();
}

/* 0x451CC0 (ecx not read; one stack argument: the settler; ret 4). The object at 0x5F916C (its class is not known) gets its
   slot 7 with (x, y, player): x is the low word of the settler's position, y the high word (signed), player the byte +0x20 >> 4.
   Only then the cell flag byte at y * width + x (width at 0x6829A8, the flag bytes at 0x681CF0) loses bit 0x20. */
void game::roles::settlers::CPioneerRole::ClearCellMark(game::simulation::ObjectBase *settler)
{
    const uint32_t spos = static_cast<uint32_t>(static_cast<int>(settler->pos));
    const uint32_t x = spos & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(spos) >> 16;
    const unsigned player = settler->Player();
    /* CTiling slot 7 (ChangeCellOwner); CTiling has no subclass, so the rebuilt member is called directly */
    game::map::CTiling::Current()->ChangeCellOwner(static_cast<int>(x), static_cast<int>(y), player);
    const int32_t width = game::map::Landscape::Get().Size();
    uint8_t *flags = game::map::Landscape::Get().CellFlags();
    flags[y * width + static_cast<int32_t>(x)] &= 0xDFu;
}

/* 0x451310 (thiscall, one argument: the settler; ret 4): virtual slot 7. The jump table at 0x4513AC with the index map at
   0x4513C0 sends states 6 (index 0), 13 (1), 16 (2) and 31 (3) to their bodies; every other state falls to the default,
   which only pops. Body 6: stepRemaining = 0, then the base step (slot 4, 0x458F20). Body 13: the task is the first node of the
   settler's list (null without a list), then ReleaseStep. Body 16: 0x451CC0 on the settler, the task moves to its next node,
   then ReleaseStep. Body 31: ReleaseStep. */
void game::roles::settlers::CPioneerRole::DispatchReleaseState(game::simulation::ObjectBase *settler)
{
    switch (state) {
    case 6:
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        break;
    case 13: {
        game::simulation::MovingEntity &mover = MovingOf(settler);
        mover.task = (mover.taskList != nullptr) ? mover.taskList->sentinel->next : nullptr;
        ReleaseStep(settler);
        break;
    }
    case 16:
        ClearCellMark(settler);
        MovingOf(settler).task = MovingOf(settler).task->next;
        ReleaseStep(settler);
        break;
    case 31:
        ReleaseStep(settler);
        break;
    default:
        break;
    }
}

/* 0x451310: thunk to CPioneerRole::DispatchReleaseState (thiscall, ret 4) */
void CC_THISCALL S4R_CPioneerRole_DispatchReleaseState(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler)
{
    self->DispatchReleaseState(settler);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CPioneerRole_ClearCellMark(void * /* ecx, not read */, game::simulation::ObjectBase *settler)
{
    game::roles::settlers::CPioneerRole::ClearCellMark(settler);
    S4R_NO_TAIL_JUMP();
}

/* walker type of the pioneer (the first argument of 0x5257F0) */
#define PIONEER_WALKER_TYPE 0

/* 0x4512E0 (thiscall, one argument: the settler; ret 4). The this pointer is not read. */
void *game::roles::settlers::CPioneerRole::MakeWalker(game::simulation::ObjectBase *settler)
{
    unsigned player = settler->Player();
    void *walker = S4R_CWalking_Create(PIONEER_WALKER_TYPE, (int)player);
    static_cast<game::movement::CWalking *>(walker)->SetPosition(-1, 0); /* slot 2 (0x523A20), a direct call */
    return walker;
}

CC_THISCALL void *S4R_CPioneerRole_MakeWalker(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler)
{
    void *walker = self->MakeWalker(settler);
    S4R_NO_TAIL_JUMP();
    return walker;
}

/* 0x450E60 (thiscall, no arguments; ret 0): the destructor body. The EH frame of the original (FuncInfo with the cleanup
   handler 0x5B35C3 only) is not reproduced: no try block runs a throwing call, so the normal path is the whole function. The
   steps follow the disassembly in order. The settler's object (table entry settlerId) is unregistered from the walker
   unless its flag Held (0x8000) is set. The cell mark 0x20 at targetPos is released; the position is not cleared (the original
   only ANDs the byte). The target object (table entry targetId, when its kind is Vehicle (2) or VehicleAlt (4)) gets its
   vtable slot 31 (byte offset 0x7C) with the settler's id. The task list is freed node by node (next is read before the
   node is unlinked and freed; the size goes down per node); the sentinel is freed and the list cleared. ResetBaseVtable
   runs last (the base vtable). */
void game::roles::settlers::CPioneerRole::Destruct()
{

    game::simulation::ObjectBase *settler = CObjectList::Instance()[settlerId];
    if (settler->HasNoFlag(ObjectFlags::Held))
        S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(settler));

    if (targetPos != 0) {
        const int index = targetPos.Y() * game::map::Landscape::Get().Size() + targetPos.X();
        game::map::Landscape::Get().CellFlags()[index] &= ROLE_CELL_BIT_RELEASE;
    }

    if (targetId != 0) {
        game::simulation::CVehicle *target = CObjectList::Instance().Get<game::simulation::CVehicle>(targetId);
        if (target != nullptr)
            target->VirtualSlot31(settler->id);
    }

    game::tasks::EntityTaskNode *sentinel = queue.sentinel;
    game::tasks::EntityTaskNode *node = sentinel->next;
    while (node != sentinel) {
        game::tasks::EntityTaskNode *following = node->next;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        CALL_OPERATOR_DELETE(node);
        --queue.size;
        node = following;
    }
    CALL_OPERATOR_DELETE(sentinel);
    queue.sentinel = nullptr;
    queue.size = 0;

}

CC_THISCALL void S4R_CPioneerRole_Destruct(game::roles::settlers::CPioneerRole *self)
{
    self->Destruct();
}

/* 0x450E40 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. The body
   is Destruct (0x450E60); the object is freed only with bit 0. */
game::roles::settlers::CPioneerRole *game::roles::settlers::CPioneerRole::ScalarDeleting(unsigned flags)
{
    this->CPioneerRole::~CPioneerRole();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

CC_THISCALL game::roles::settlers::CPioneerRole *S4R_CPioneerRole_ScalarDeleting(game::roles::settlers::CPioneerRole *self, unsigned flags)
{
    game::roles::settlers::CPioneerRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

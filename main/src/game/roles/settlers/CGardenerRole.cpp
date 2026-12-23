/**
 * @file CGardenerRole.cpp
 * @brief CGardenerRole (RTTI, vtable 0x5C72C8, role id 0xD = GARDENER), derived from ISelectableSettlerRole
 * @details
 *   `src/game/roles/settlers/CGardenerRole.cpp` (with `CGardenerRole.hpp`)
 *   Construct (0x44B5B0: ISelectableSettlerRole::Construct, the byte +0x30 (undefined in the original, stored as 0; BUGS.md row 138), the queue sentinel at +0x34, dword +0x38 = 0; hooked). Its stream constructor Load (0x44B730: ISelectableSettlerRole::Load 0x452CC0 first, the byte +0x30 from the stale stream slot (BUGS.md row 140), the queue sentinel, the vtable, the version 1 check (settler exception), the entries via `ReadEntityObject` and `EntityTaskList::PushBack`, queueSkipCount, and the ints +0x3C to +0x50; hooked). Not rebuilt: the EH cleanup frame of 0x44B730 (0x5B3413, it frees a partly read queue when a read throws). Original: the logic step, the goal handler, the destructor body 0x44B660 (called by address by the rebuilt scalar deleting destructor 0x44B640) and the save (see the .cpp header). Checked: checkrets 2156 hooks, 0 mismatches; seed trace dark-test (`1-dark-test.map`) 6/6 IDENTICAL with the hook skipped and on. The loader is not run in any test (no gardener save).
 */

/* CGardenerRole.cpp - CGardenerRole (CGardenerRole.hpp): 0x44B5B0 (Construct), 0x44B730 (Load), 0x44BFF0 (QueueStep, slot 9), 0x44BA10 (ResetQueue, slot 3),
   0x44BA70 (Start, slot 11), 0x44BAC0 (NewTask, slot 5), 0x44BAF0 (Release, slot 16), 0x44B620 (TypeId, slot 18) */
#include "game/objects/CDecoObject.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/objects/CMushroom.hpp"
#include "s4.h"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CGardenerRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/map/Landscape.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/roles/CEventHelper.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/objects/BuildOverRule.hpp"
#include "game/EntityAction.hpp"
#include "util/CRandom.hpp"
#include "game/simulation/CSettlers.hpp"
#include "CInputProcessor.hpp"
#include "msvc6_stream.h"
#include "game/CPlayerManager.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/CGameType.hpp"
#include "game/states/CStateGame.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;


/* the settler's fields the gardener's functions use (the settler object is larger than ObjectBase) */

/* original functions still called (their stack cleanup as in the disassembly) */

namespace game {
namespace roles {
namespace settlers {

/* 0x44B5B0 (thiscall, no arguments; ret 0; returns this) */
CGardenerRole *CGardenerRole::Construct()
{
    ISelectableSettlerRole::Construct();
    /* the original copies the byte [esp+0x07] of its own frame into +0x30; no instruction writes that slot, so the value is
       undefined (BUGS.md row 138). The rebuild stores 0. */
    fields.queue.allocator = 0;
    fields.queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(InitListSentinel(game_new(0x20)));
    fields.queue.size = 0;
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005C72C8);
    return this;
}

/* 0x44B730 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor. The order of the original:
   1. ISelectableSettlerRole::Load (0x452CC0).
   2. The byte +0x30 is copied from the stream argument's stack slot, which no instruction writes: the low byte of the stream
      pointer (BUGS.md row 140; the rebuild reads the low byte of the stream's address, the same value).
   3. The queue: the sentinel of 0x20 bytes (the original's 0x4474D0 with two null arguments), the count +0x38 = 0.
   4. The vtable 0x5C72C8.
   5. The version (unsigned) must be 1, else the settler exception (ThrowSettlerLoadError).
   6. The count (unsigned): for each entry, the object of the persistence registry as a CEntityTask, inserted after the
      sentinel (0x447470, the same as the thief's list), the count +0x38 goes up by one.
   7. The byte +0x0C (queueSkipCount) is a 16-bit value (its low byte).
   8. The ints +0x3C, +0x40, +0x44, +0x48, +0x4C and +0x50 (targetX, targetY, cellX, cellY, dword4C, dword50). */
CGardenerRole &CGardenerRole::Load(msvc6::IStream &stream)
{
    ISelectableSettlerRole::Load(stream);
    fields.queue.allocator = (uint8_t)(uintptr_t)&stream; /* bug of the original kept (BUGS.md row 140) */

    fields.queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(InitListSentinel(game_new(0x20)));
    fields.queue.size = 0;
    *reinterpret_cast<void **>(this) = (void *)0x005C72C8;

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        game::roles::ThrowSettlerLoadError();

    unsigned count = 0;
    stream >> &count;
    for (unsigned i = 0; i < count; ++i) {
        game::tasks::CEntityTask *entity = game::roles::ReadEntityObject(stream);
        fields.queue.PushBack(entity);
    }

    queueSkipCount = game::roles::ReadByteField(stream);
    stream >> &fields.targetX;
    stream >> &fields.targetY;
    stream >> &fields.cellX;
    stream >> &fields.cellY;
    stream >> &fields.dword4C;
    stream >> &fields.dword50;
    return *this;
}

/* 0x44BFF0 (thiscall, one argument: the settler; ret 4). The queue step: the current node moves to its next node; at the
   end of the list the node becomes the last one's next (or 0 without a list), then the logic step runs in both cases. */
void CGardenerRole::QueueStep(game::simulation::ObjectBase *settler)
{

    game::simulation::MovingEntity &mover = MovingOf(settler);
    game::tasks::EntityTaskNode *next = mover.task->next;
    mover.task = next;

    game::tasks::EntityTaskList *queue = mover.taskList;
    game::tasks::EntityTaskNode *tail = queue->sentinel; /* the list sentinel */
    if (next == tail) {
        /* bug of the original kept: the queue pointer is dereferenced above (queue->sentinel), so the null test below can never
           be false: a settler without a queue crashes in the read of queue->sentinel */
        if (queue != nullptr)
            mover.task = tail->next;
        else
            mover.task = nullptr;
    }
    LogicStep(settler);
}

/* 0x44BA10 (thiscall, one argument: the settler; ret 4). Starts the settler's queue at this role's list and skips the
   entries counted by the role's byte +0x0C. */
void CGardenerRole::ResetQueue(game::simulation::ObjectBase *settler)
{
    settler->Reregister();

    if (fields.queue.size != 0) {
        static_cast<game::simulation::MovingEntity *>(settler)->word48 = 0xFFFF;
        MovingOf(settler).taskList = &fields.queue;
    }

    game::tasks::EntityTaskList *ref = MovingOf(settler).taskList;
    if (ref != nullptr) {
        MovingOf(settler).task = ref->sentinel->next;
    } else {
        MovingOf(settler).task = nullptr;
    }

    uint8_t *skip = &queueSkipCount;
    while (*skip != 0) {
        MovingOf(settler).task = MovingOf(settler).task->next;
        *skip = static_cast<uint8_t>(*skip - 1);
    }
}

/* 0x44BA70 (thiscall, one argument: the settler; ret 4). Virtual slot 11: the settler gets this role's id, the flags, and
   the role's target and marks are cleared. */
void CGardenerRole::Start(game::simulation::ObjectBase *settler)
{
    settlerId = settler->id;                                    /* ISettlerRole::settlerId: the settler's id (carrier field, same use) */
    settler->AddFlag(ObjectFlags::SettlerGoal | ObjectFlags::Bit16 | ObjectFlags::Bit17);
    settler->Reregister();

    fields.cellX = -1;
    fields.cellY = -1;
    fields.targetX = 0;
    fields.targetY = 0;
    fields.dword4C = 0;
    fields.dword50 = 0;
    taskObjectId = 0;
}

/* 0x44BAC0 (thiscall, one argument: the settler; ret 4). Virtual slot 5: creates the task of the settler's kind (the
   settler's byte +0x20 high nibble) and initialises it through its slot 2 with (-1, 0). Returns the task. */
void *CGardenerRole::NewTask(game::simulation::ObjectBase *settler)
{
    int kind = static_cast<int>(settler->Player());
    void *task = S4R_CWalking_Create(0, kind);
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(task, 2))(task, -1, 0);
    return task;
}

/* 0x44BAF0 (thiscall, two arguments: the settler, the value; ret 8). Virtual slot 16, the release. When the role's target
   object (taskObjectId) is a deco object (kind 0x20) whose buildOver (+0x44) is 0, the object's slot 10 gives a value and the cell
   marks (0x40FC10) are set for its position; then the target word is cleared and the base release runs. */
void CGardenerRole::Release(game::simulation::ObjectBase *settler, int value)
{
    if (taskObjectId != 0) {
        game::simulation::ObjectBase *obj = CObjectList::Instance()[taskObjectId];
        if (obj != nullptr && obj->kind == game::simulation::ObjectKind::DecoObject &&
            static_cast<game::simulation::CDecoObject *>(obj)->buildOver == static_cast<game::simulation::BuildOverRule>(0)) {
            int x = obj->pos.X();
            int y = obj->pos.Y();
            int result = ((int (CC_THISCALL *)(void *))VFUNC(obj, 10))(obj);
            game::simulation::CDecoObjects::Instance().SetCellMarks(x, y, obj->type, result);
        }
        taskObjectId = 0;
    }
    /* no tail jump: the hook thunk keeps its own ret 8 (tools\checkrets.py cannot follow a jump through eax) */
    ReleaseBase(settler, value);
}

/* 0x44B620 (thiscall, no arguments; ret 0). Virtual slot 18: the role id. */
int CGardenerRole::TypeId()
{
    return static_cast<int>(game::roles::SettlerRoleId::GARDENER);
}

/* the settler's cell (its position) loses the flag bit 0x20 (the byte of the cell flags at y * width + x) */
static void ClearSettlerCellBit20(const game::simulation::ObjectBase *settler)
{
    const game::map::Landscape land = game::map::Landscape::Get();
    land.CellFlags()[settler->pos.Y() * land.Size() + settler->pos.X()] &= 0xDF;
}

/* 0x44BB70 (thiscall, one argument: the settler; ret 4). Virtual slot 7: the state switch of the logic step. The jump table
   of the original maps the states 6, 0x0D, 0x10 and 0x1F; every other state logs 0x4F69B0 and returns. */
void CGardenerRole::StateSwitch(game::simulation::ObjectBase *settler)
{
    if (state == 6) {
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        return;
    }
    if (state == 0x1F) {
        ReleaseStep(settler);
        return;
    }
    if (state == 0x0D) {
        if (taskObjectId != 0) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[taskObjectId];
            if (obj != nullptr) {
                ((void (CC_THISCALL *)(void *, int))VFUNC(obj, 8))(obj, 1);
                fields.cellX = -1;
                fields.cellY = -1;
                ClearSettlerCellBit20(settler);
            }
            taskObjectId = 0;
        }
        ReleaseStep(settler);
        return;
    }
    if (state == 0x10) {
        ClearSettlerCellBit20(settler);
        fields.cellX = -1;
        fields.cellY = -1;
        const int kind = static_cast<int>(settler->Player());
        void *manager = *reinterpret_cast<void **>(0x0064F0C0u);
        ((void (CC_THISCALL *)(void *, int, int, int))VFUNC(manager, 4))(
            manager, settler->pos.X(), settler->pos.Y(), kind);
        ReleaseStep(settler);
        return;
    }
    /* the log line of the unknown task (cdecl: the format only) */
    S4R_Trace(reinterpret_cast<const char *>(0x00629A44u));
}

/* the cell mark of the role (cellX, cellY): when cellX is not -1, bit 0x20 of the cell's flag byte (0x681CF0 + y * width + x)
   is cleared and both marks become -1. The goal handler runs this block twice (the original's two copies). */
static void ClearCellMark(CGardenerRole *self)
{
    if (self->fields.cellX == -1)
        return;
    const int32_t width = game::map::Landscape::Get().Size();
    uint8_t *flags = game::map::Landscape::Get().CellFlags();
    uint8_t *cell = flags + width * self->fields.cellY + self->fields.cellX;
    *cell = static_cast<uint8_t>(*cell & 0xDF);
    self->fields.cellX = -1;
    self->fields.cellY = -1;
}

/* the notification of the manager at 0x65F01C (a pointer global; virtual slot 11, thiscall, four stack arguments, callee
   cleans): the kind, the settler's player, the settler's id and one word */
static void NotifyManager(int kind, const game::simulation::ObjectBase *settler, int word)
{
    void *manager = static_cast<void *>(game::ai::CAIMain::Current());
    ((void (CC_THISCALL *)(void *, int, int, int, int))VFUNC(manager, 11))(
        manager, kind, static_cast<int>(settler->Player()), static_cast<int>(settler->id), word);
}

/* 0x44C040 (thiscall, two arguments: the settler, the event; ret 8). Virtual slot 14: the goal handler. The event's type
   selects the case through the original's jump table: 7 (0x44C37F), 13 (0x44C068), 17 (0x44C09B), 24 (0x44C1CE) and 25
   (0x44C310); every other type is the default at 0x44C3DD. The EH frame of the original is not reproduced: this function has
   none. */
void CGardenerRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    switch (ev->type) {
    case 7: {
        /* 0x44C37F: the flags lose 0x8000 and gain 0x2000; the settler's own goal goes out (its kind and the word at +0x0C);
           the state becomes 0x1B; the manager gets 0x15 with the event's objectId as the word */
        settler->flags = static_cast<ObjectFlags>((static_cast<uint32_t>(settler->flags) & 0xFFFF7FFFu) | 0x2000u);
        game::roles::GoalTable::SendOwnGoal(settler);
        state = 0x1B;
        NotifyManager(0x15, settler, static_cast<int>(ev->objectId));
        return;
    }
    case 13: {
        /* 0x44C068: the trace line; then the role's slot 32 gets the settler, the role's fields (+0x30), the event's entity,
           flags and objectId */
        S4R_Trace(reinterpret_cast<const char *>(0x00629B04u));
        ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, void *, uint32_t, uint32_t, uint32_t))VFUNC(this, 32))(
            this, settler, &fields, ev->entity, ev->flags, ev->objectId);
        return;
    }
    case 17: {
        /* 0x44C09B: the first cell mark is released; only the event with subType 13 goes on. The taking helper (0x452E80)
           may take the event. Otherwise the role's target object (taskObjectId) loses its cell mark when it is a deco object
           without buildOver, its taskObjectId is cleared, the second cell mark is released, and the goal goes out at the
           entity's position: the flag 4 of the event's objectId picks the goal word 0xB0 (no target stored) or 0xAE (the
           target is stored, and dword4C and dword50 are zeroed). */
        ClearCellMark(this);
        if (ev->subType != 13)
            return;
        if (game::roles::CEventHelper::Take(this, settler, ev))
            return;
        if (taskObjectId != 0) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[taskObjectId];
            if (obj != nullptr && obj->kind == game::simulation::ObjectKind::DecoObject &&
                static_cast<game::simulation::CDecoObject *>(obj)->buildOver == static_cast<game::simulation::BuildOverRule>(0)) {
                const int x = obj->pos.X();
                const int y = obj->pos.Y();
                const uint16_t type = obj->type;
                const int mark = ((int (CC_THISCALL *)(void *))VFUNC(obj, 10))(obj);
                game::simulation::CDecoObjects::Instance().SetCellMarks(x, y, type, mark);
            }
            taskObjectId = 0;
        }
        ClearCellMark(this);
        const uint32_t entity = ev->entity;
        const int x = static_cast<int>(entity & 0xFFFFu);
        const int y = static_cast<int>(entity) >> 16;
        uint16_t goalWord;
        if ((ev->objectId & 4u) != 0) {
            goalWord = 0xB0;
        } else {
            fields.targetX = x;
            fields.targetY = y;
            fields.dword50 = 0;
            fields.dword4C = 0;
            goalWord = 0xAE;
        }
        SetTargetPos(settler, x, y);
        game::roles::GoalTable::Send(settler, settler->Race(), goalWord);
        return;
    }
    case 24: {
        /* 0x44C1CE: the goal table entry of the settler (its kind and type). The target object (the event's objectId) answers
           its slot 35 with (1, the settler's id). When the answer is not 0 and the target has a flag of 0x3000000, the role's
           target becomes the answer; the goal goes out with the entry's first word; the settler leaves the selection of the
           local player; the target gets its slot 41; the settler's flags lose 0x2200; the object manager at 0x62C8DC gets its
           slot 7 with the settler's id; the manager gets 0x12, with the role's targetId read at that point. Otherwise the
           settler's flags gain 0x2000 and its own goal goes out. */
        uint8_t *entry = game::roles::GoalTable::Entry(settler->Race(), settler->type);
        game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[ev->objectId];
        const int answer = ((int (CC_THISCALL *)(void *, int, int))VFUNC(target, 35))(
            target, 1, static_cast<int>(settler->id));
        if (answer != 0 && (static_cast<uint32_t>(target->flags) & 0x03000000u) != 0) {
            SetTarget(settler, answer);
            game::roles::GoalTable::Send(settler, settler->Race(), game::roles::GoalTable::Word(entry, 0));
            if (game::CPlayerManager::LocalPlayer() == static_cast<int32_t>(settler->Player()))
                game::CInputProcessor::Instance().RemoveId(static_cast<int>(settler->id));
            ((void (CC_THISCALL *)(void *, int))VFUNC(target, 41))(target, static_cast<int>(settler->id));
            settler->flags = static_cast<ObjectFlags>(static_cast<uint32_t>(settler->flags) & 0xFFFFDDFFu);
            void *objects = GAME_VAR(void *, 0x0062C8DC);
            ((void (CC_THISCALL *)(void *, int))VFUNC(objects, 7))(objects, static_cast<int>(settler->id));
            NotifyManager(0x12, settler, targetId);
            return;
        }
        settler->flags = static_cast<ObjectFlags>(static_cast<uint32_t>(settler->flags) | 0x2000u);
        game::roles::GoalTable::SendOwnGoal(settler);
        return;
    }
    case 25: {
        /* 0x44C310: the role's targetId is zeroed; CSettlers::Report (0x455660, on the settler table at 0x72C450) gets the settler's
           id and the entity's x (low word) and y (high word); the settler is re-registered; its flags lose 0x8000 and gain 0x2100;
           the state becomes 0x1B; the manager gets 0x15 with targetId (zero) */
        const uint32_t entity = ev->entity;
        const int x = static_cast<int>(entity & 0xFFFFu);
        const int y = static_cast<int>(entity) >> 16;
        targetId = 0;
        (&game::simulation::CSettlers::Instance())->Report(static_cast<int>(settler->id), x, y);
        settler->Reregister();
        settler->flags = static_cast<ObjectFlags>((static_cast<uint32_t>(settler->flags) & 0xFFFF7FFFu) | 0x2100u);
        state = 0x1B;
        NotifyManager(0x15, settler, targetId);
        return;
    }
    default:
        /* 0x44C3DD: unless the settler's flag 0x20000000 is set, the trace line with the type, then the settler is registered
           for one logic step */
        if ((static_cast<uint32_t>(settler->flags) & 0x20000000u) == 0) {
            S4R_Trace(reinterpret_cast<const char *>(0x00629ACCu), ev->type);
            settler->RegisterForLogicUpdate(1);
        }
        return;
    }
}

/* 0x44C470 (stdcall-like: four stack arguments x, y, searchType, flag; ret 0x10; ecx is not read, so static; returns al): the
   cell test of the searches. The order of the original: the cell (x, y) must be inside the map (unsigned compares with the width
   at 0x6829A8); its flag byte at 0x681CF0 + y * width + x: with flag 0 the mask is searchType != 0 plus 0x20, with flag 1 the
   cell must have bit 0x20 (the mask is searchType != 0). A cell whose mask bit is set fails. searchType 0 checks the cell
   (x + 1, y - 1): its tile word (0x6829A4) selects a 20-byte record at 0x9040FC whose object (the list at 0x738A4C) must be a deco
   object (kind 0x20) with flag 0x02000000, a type of 0xD4, 0xD5 or 0xD6, and a nonzero byte +0x44. searchType 1 reads the word
   at 0x681E08 of the cell: when it is 0 or the flag is set, bit 4 of the cell flags decides. Any other type traces 0x629B50
   and returns 0. The EH-free body has no frame; the original is not called. */
bool CGardenerRole::TestCell(int x, int y, int searchType, bool flag)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (!(static_cast<uint32_t>(x) < width && static_cast<uint32_t>(y) < width))
        return false;
    const uint32_t index = width * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
    const uint8_t *cellFlags = game::map::Landscape::Get().CellFlags();
    const uint8_t cell = cellFlags[index];

    uint8_t mask = searchType != 0 ? 1 : 0;
    if (!flag) {
        mask |= 0x20;
    } else if ((cell & 0x20) == 0) {
        return false;
    }
    if ((mask & cell) != 0)
        return false;

    if (searchType == 0) {
        const uint32_t nx = static_cast<uint32_t>(x) + 1u;
        const uint32_t ny = static_cast<uint32_t>(y) - 1u;
        if (!(ny < width && nx < width))
            return false;
        const uint16_t tile = game::map::Landscape::Get().ObjectStore()[ny * width + nx];
        if (tile == 0)
            return false;
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[tile];
        if (obj->kind != game::simulation::ObjectKind::DecoObject)
            return false;
        if ((static_cast<uint32_t>(obj->flags) & 0x02000000u) == 0)
            return false;
        const uint16_t type = obj->type;
        if (type != 0xD4 && type != 0xD5 && type != 0xD6)
            return false;
        return static_cast<uint8_t>(static_cast<game::simulation::CDecoObject *>(obj)->buildOver) != 0;
    }
    if (searchType == 1) {
        const uint16_t word = game::map::Landscape::Get().CellWords()[index];
        if (word != 0 && !flag)
            return false;
        return (cell & 4) != 0;
    }
    S4R_Trace(reinterpret_cast<const char *>(0x00629B50u), searchType);
    return false;
}

/* 0x44C5A0 (thiscall, two arguments: the settler, the search type; ret 8; returns al). The order of the original:
   1. The window of the spiral table at 0x66E6EC (4 bytes an entry: dx at +0, dy at +1, signed) is dword50 .. dword50 + 0x2F;
      the bound is re-read each step (dword50 + 0x30, unsigned wrap, compared signed); when the first index is not below it,
      the search returns 0.
   2. For each index: the cell (x, y) = the settler's cell (+0x18: x low word, y high word) plus (dx, dy) must be inside the
      map (unsigned); its tile word (0x681DFC) record's low word (0x9040FC + 20 * word) must equal the settler's cell key.
   3. TestCell (x, y, searchType, false) must pass. Then count++, and the metric of the cell is
      P^2 + 2 * (D^2 + (50 B)^2) + (50 A)^2 (unsigned 32-bit), with dx = x - targetX, dy = y - targetY, A = 2 dx - dy,
      P = 87 dy, and, from the settler's cell (sx, sy): B = 2 (x - sx) - (y - sy), D = 87 (y - sy). A cell with a metric below the
      best (initially 0xFFFFFFFF) becomes the best. After the count is above 0x1F the search ends.
   4. No best cell: return 0. Otherwise the old cell mark (cellX, cellY, when cellX is not -1) loses bit 0x20, the best cell gets
      bit 0x20, cellX, cellY become the best cell, dword4C and dword50 become 0. searchType 0: SetTargetPos (0x459000) and the
      goal 0xAE; searchType 1: the same with 0xAF; any other type traces 0x629B78 and returns 1 (no goal). */
bool CGardenerRole::SearchCell(game::simulation::ObjectBase *settler, int searchType)
{
    const int32_t first = static_cast<int32_t>(fields.dword50);
    const int32_t bound = static_cast<int32_t>(static_cast<uint32_t>(fields.dword50) + 0x30u);
    if (first >= bound)
        return false;

    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    const uint16_t *tiles = game::map::Landscape::Get().TileIds();
    const int8_t *spiral = reinterpret_cast<const int8_t *>(0x0066E6EC);
    const int32_t sx = settler->pos.X();
    const int32_t sy = settler->pos.Y();
    const uint16_t settlerTile = tiles[static_cast<uint32_t>(sy) * width + static_cast<uint32_t>(sx)];
    const uint32_t key = *reinterpret_cast<const uint32_t *>(0x009040FC + 20u * settlerTile) & 0xFFFFu;
    const int32_t tx = fields.targetX;
    const int32_t ty = fields.targetY;

    uint32_t bestMetric = 0xFFFFFFFFu;
    int32_t bestX = -1;
    int32_t bestY = 0;
    int32_t count = 0;
    for (int32_t i = first; i < bound; ++i) {
        const int32_t x = sx + spiral[4 * i];
        const int32_t y = sy + spiral[4 * i + 1];
        if (!(static_cast<uint32_t>(y) < width && static_cast<uint32_t>(x) < width))
            continue;
        const uint16_t tile = tiles[static_cast<uint32_t>(y) * width + static_cast<uint32_t>(x)];
        if ((*reinterpret_cast<const uint32_t *>(0x009040FC + 20u * tile) & 0xFFFFu) != key)
            continue;
        if (!TestCell(x, y, searchType, false))
            continue;

        ++count;
        const uint32_t dyT = static_cast<uint32_t>(y - ty);
        const uint32_t dxT = static_cast<uint32_t>(x - tx);
        const uint32_t a = 2u * dxT - dyT;
        const uint32_t p = 87u * dyT;
        const uint32_t dyS = static_cast<uint32_t>(y - sy);
        const uint32_t dxS = static_cast<uint32_t>(x - sx);
        const uint32_t b = 2u * dxS - dyS;
        const uint32_t d = 87u * dyS;
        const uint32_t mixed = d * d + (50u * b) * (50u * b);
        const uint32_t metric = p * p + 2u * mixed + (50u * a) * (50u * a);
        if (metric < bestMetric) {
            bestMetric = metric;
            bestX = x;
            bestY = y;
        }
        if (count > 0x1F)
            break;
    }

    if (bestX == -1)
        return false;

    uint8_t *cellFlags = game::map::Landscape::Get().CellFlags();
    if (fields.cellX != -1)
        cellFlags[width * static_cast<uint32_t>(fields.cellY) + static_cast<uint32_t>(fields.cellX)] &= 0xDF;
    cellFlags[width * static_cast<uint32_t>(bestY) + static_cast<uint32_t>(bestX)] |= 0x20;
    fields.cellX = bestX;
    fields.cellY = bestY;
    fields.dword50 = 0;
    fields.dword4C = 0;

    if (searchType == 0) {
        SetTargetPos(settler, bestX, bestY);
        game::roles::GoalTable::Send(settler, settler->Race(), 0xAE);
        return true;
    }
    if (searchType == 1) {
        SetTargetPos(settler, bestX, bestY);
        game::roles::GoalTable::Send(settler, settler->Race(), 0xAF);
        return true;
    }
    S4R_Trace(reinterpret_cast<const char *>(0x00629B78u), searchType);
    return true;
}

/* 0x44B660 (thiscall, no arguments; ret 0): the destructor body. The order of the original: the vtable 0x5C72C8; the object of the
   list at word +0x12 (the kind's object) is unregistered by 0x526040 (cdecl) when its flags lack 0x8000; when cellX is not -1 the
   cell (cellX, cellY) loses bit 0x20; the queue nodes are unlinked and freed (0x5AFEF6) one by one, the count dropping by one
   each; the sentinel is freed (also when it is the only node), the sentinel and the count become 0; then the base destructor
   body ResetBaseVtable (0x452CB0). The EH frame of the original is not reproduced (it has no catch block). */
void CGardenerRole::DestroyBody()
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005C72C8);

    game::simulation::ObjectBase *kindObject = game::simulation::CObjectList::Instance()[settlerId];
    if ((static_cast<uint32_t>(kindObject->flags) & 0x8000u) == 0)
        S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(kindObject));

    if (fields.cellX != -1) {
        const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
        uint8_t *cellFlags = game::map::Landscape::Get().CellFlags();
        cellFlags[width * static_cast<uint32_t>(fields.cellY) + static_cast<uint32_t>(fields.cellX)] &= 0xDF;
    }

    game::tasks::EntityTaskNode *const sentinel = fields.queue.sentinel;
    game::tasks::EntityTaskNode *node = sentinel->next;
    while (node != sentinel) {
        game::tasks::EntityTaskNode *const current = node;
        node = current->next;
        current->prev->next = current->next;
        current->next->prev = current->prev;
        CALL_OPERATOR_DELETE(current);
        fields.queue.size = fields.queue.size - 1;
    }
    CALL_OPERATOR_DELETE(fields.queue.sentinel);
    fields.queue.sentinel = nullptr;
    fields.queue.size = 0;

    ResetBaseVtable();
}

/* the shared tail of the funghi state (0x44BE5A, also reached from the other paths of 0x44BD96): when the role's cell mark (cellX) is
   set, the settler's own cell loses bit 0x20, the marks become -1 and the trace "Funghi disappeared" is written; then the release step */
static void FunghiTail(CGardenerRole *self, game::simulation::ObjectBase *settler)
{
    if (self->fields.cellX != -1) {
        ClearSettlerCellBit20(settler);
        self->fields.cellX = -1;
        self->fields.cellY = -1;
        S4R_Trace("GardenerRole: Funghi disappeared! This should not happen!");
    }
    self->ReleaseStep(settler);
}

/* 0x44BCD0 (thiscall, one argument: the settler; ret 4; virtual slot 10): the logic step of the gardener. The role's
   WalkCheck (0x452F40) ends the step when it is true; then SetCursor (0x459020) with the settler's current queue node (+8).
   The state (+4, signed) minus 7 selects the case of the original's jump table (25 entries): 7 and 10 walk to the next step
   (the state becomes 6), 13 looks for a funghi on the cell before the settler and makes the job object, 16 waits in place,
   17 draws a random goal, 24 sends the settler's job to the object of word +0x20 (slot 32), 31 counts the steps of the
   job; every other state (and the states outside 7..31) writes "GardenerRole - TakeJob unknown task".
   The EH frame of the original (0x5B342B) is not reproduced: it only frees the block of the job object when its constructor
   throws, and the block is a raw pointer here. The job object's constructor (0x4114D0) is CMushroom::Construct and its
   allocation (0x4116E0) is CDecoObjects::AllocBlock. The original's callees 0x44C470, 0x44C5A0, 0x44C440 are called by their addresses. */
void CGardenerRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    if (WalkCheck(settler))
        return;
    SetCursor(settler, MovingOf(settler).task->record);

    switch (static_cast<int>(static_cast<int8_t>(state))) {
    case 7:
    case 10: {                              /* 0x44BEA6 and 0x44BEBC (the same code) */
        MovingOf(settler).frame = 1;
        if (stepX > 0 || stepY > 0)
            SetTargetPos(settler, stepX, stepY);
        /* 0x44BEE3: the next position of the walk (the step added to the target position) */
        const int p = static_cast<int>(targetPos);
        const int newp = (p & 0xFFFF) + ((((p >> 16) + stepY) << 16) + stepX);
        targetPos = newp;
        WalkSettler(settler, newp, 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    }

    case 13: {                              /* 0x44BD96: a funghi on the cell in front of the settler (y - 1) */
        const int x = settler->pos.X();
        const int y = settler->pos.Y();
        if (!TestCell(x, y, 0, true)) {
            /* 0x44BE55: the shared tail */
            FunghiTail(this, settler);
            return;
        }
        MovingOf(settler).action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate(static_cast<int8_t>(duration));

        /* the object id of the cell (y - 1, x) in the object store (one word a cell; the word at index + 1 as the original reads it) */
        const int width = game::map::Landscape::Get().Size();
        const int index = (y - 1) * width + x;
        const unsigned objectId = game::map::Landscape::Get().ObjectStore()[index + 1];
        game::simulation::ObjectBase *obj = nullptr;
        if (objectId != 0)
            obj = game::simulation::CObjectList::Instance()[objectId];
        if (obj == nullptr || reinterpret_cast<const uint8_t *>(obj)[0x44] == 0) {
            FunghiTail(this, settler);
            return;
        }

        const int id = game::simulation::CObjectList::Instance().AllocId();
        /* the job object: a block of 0x50 bytes of the deco pool (the second copy of AllocBlock, 0x4116E0), constructed as a
           mushroom from the object at obj (its bytes +0x24 and +0x4A are read by the constructor) */
        void *block = game::simulation::CDecoObjects::AllocBlock(0x50);
        if (block != nullptr) {
            static_cast<game::simulation::CMushroom *>(block)->Construct(reinterpret_cast<const uint8_t *>(obj), id, x + 1, y - 1);
        }
        SetTask(id);
        return;
    }

    case 16: {                              /* 0x44BD5F: the settler waits in place when the cell in front of it is free */
        if (!TestCell(settler->pos.X(), settler->pos.Y(), 1, true)) {
            ReleaseStep(settler);
            return;
        }
        MovingOf(settler).action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate(static_cast<int8_t>(duration));
        return;
    }

    case 17: {                              /* 0x44BD2B: a random goal of the gardener, one to sixteen logic steps */
        MovingOf(settler).action = game::EntityAction::None;
        util::CRandom &generator = game::CGameType::Running().random;
        const uint32_t seed = generator.Step();
        settler->RegisterForLogicUpdate(static_cast<int>(((seed >> 16) & 0xF) + 1));
        return;
    }

    case 24: {                              /* 0x44BF6C: the object of word +0x20 gets the settler's id (its slot 32) */
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[targetId];
        ((void (CC_THISCALL *)(void *, unsigned))VFUNC(obj, 32))(obj, static_cast<unsigned>(settler->id));
        return;
    }

    case 31: {                              /* 0x44BF20: the job's steps are counted; the last one goes on, the others wait */
        if (SearchCell(settler, 0))
            return;
        if (SearchCell(settler, 1))
            return;
        fields.dword50 += 0x30;
        const int count = fields.dword4C + 1;
        fields.dword4C = count;
        if (count <= 0x38) {
            MovingOf(settler).frame = 0;
            settler->RegisterForLogicUpdate(1);
            return;
        }
        game::roles::GoalTable::SendOwnGoal(settler);
        return;
    }

    default:                                /* 0x44BF8A: the trace of the unknown task */
        S4R_Trace("GardenerRole - TakeJob unknown task");
        return;
    }
}

}
}
}

CC_THISCALL void S4R_CGardenerRole_HandleEvent(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGardenerRole_QueueStep(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_THISCALL void S4R_CGardenerRole_ResetQueue(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->ResetQueue(settler);
}

CC_THISCALL void S4R_CGardenerRole_Start(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->Start(settler);
}

CC_THISCALL void *S4R_CGardenerRole_NewTask(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler)
{
    return self->NewTask(settler);
}

CC_THISCALL void S4R_CGardenerRole_Release(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler, int value)
{
    self->Release(settler, value);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_THISCALL game::roles::settlers::CGardenerRole *S4R_CGardenerRole_Construct(game::roles::settlers::CGardenerRole *self)
{
    return self->Construct();
}

CC_THISCALL void S4R_CGardenerRole_LogicUpdate(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL bool S4R_CGardenerRole_SearchCell(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler, int searchType)
{
    const bool result = self->SearchCell(settler, searchType);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGardenerRole_DestroyBody(game::roles::settlers::CGardenerRole *self)
{
    self->DestroyBody();
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x44B730 (thiscall, one argument: the stream; ret 4); returns the role */
void *CC_THISCALL S4R_CGardenerRole_Load(game::roles::settlers::CGardenerRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL int S4R_CGardenerRole_TypeId(game::roles::settlers::CGardenerRole *self)
{
    return self->TypeId();
}

CC_THISCALL void S4R_CGardenerRole_StateSwitch(game::roles::settlers::CGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->StateSwitch(settler);
    S4R_NO_TAIL_JUMP();
}

/* 0x44B630 (thiscall, no arguments; ret 0; virtual slot 0): the global at 0x006299FC */
int32_t game::roles::settlers::CGardenerRole::ReturnGlobal6299FC()
{
    return GAME_VAR(int32_t, 0x006299FC);
}

int32_t CC_THISCALL S4R_CGardenerRole_ReturnGlobal6299FC(game::roles::settlers::CGardenerRole *self)
{
    const int32_t result = self->ReturnGlobal6299FC();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x44B640 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. The body
   0x44B660 (the original destructor, with its EH frame) is called by its address; the object is freed only with bit 0. */
game::roles::settlers::CGardenerRole *game::roles::settlers::CGardenerRole::ScalarDeleting(unsigned flags)
{
    DestroyBody();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

CC_THISCALL game::roles::settlers::CGardenerRole *S4R_CGardenerRole_ScalarDeleting(game::roles::settlers::CGardenerRole *self, unsigned flags)
{
    game::roles::settlers::CGardenerRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace {

/* the tasks of a queue, as the dump walks them (0x44B880): each node's record gets its slot 1 (the dump) with the stream, in list
   order; the head is the list's sentinel */
void DumpQueueTasks(game::tasks::EntityTaskNode *head, msvc6::OStream &stream)
{
    for (game::tasks::EntityTaskNode *node = head->next; node != head; node = node->next) {
        void *record = &node->record;
        ((void (CC_THISCALL *)(void *, void *))VFUNC(record, 1))(record, &stream);
    }
}

/* the dump's index value: the number of nodes before the task of the object with the id (its +0x5C, read once, and only when the
   queue has entries and the count is not 0) as a byte; it is written when it is below the count, else 0 */
int DumpTaskIndex(game::tasks::EntityTaskNode *head, unsigned count, uint16_t objectId)
{
    uint8_t index = 0;
    if (count != 0 && head->next != head) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[objectId];
        game::tasks::EntityTaskNode *want = game::roles::ISettlerRole::MovingOf(object).task;
        game::tasks::EntityTaskNode *node = head->next;
        while (node != want) {
            node = node->next;
            index = static_cast<uint8_t>(index + 1);
            if (node == head)
                break;
        }
    }
    return static_cast<unsigned>(index) < count ? static_cast<int>(index) : 0;
}

}

/* 0x44B880 (thiscall, one argument: the stream; ret 4; virtual slot 1). ISelectableSettlerRole::Dump (0x452D30, rebuilt) runs first;
   then ' ' 1 ' ' (unsigned), the queue count (+0x38, unsigned), the queue's tasks, the index (int), and the ints +0x3C, +0x40, +0x44,
   +0x48, +0x4C and +0x50. */
void game::roles::settlers::CGardenerRole::Dump(msvc6::OStream &stream)
{
    game::roles::ISelectableSettlerRole::Dump(stream);
    stream << ' ' << 1u << ' ';
    const unsigned count = static_cast<unsigned>(fields.queue.size);
    stream << ' ' << count << ' ';
    DumpQueueTasks(fields.queue.sentinel, stream);
    stream << ' ' << DumpTaskIndex(fields.queue.sentinel, count, settlerId) << ' ';
    stream << ' ' << fields.targetX << ' ';
    stream << ' ' << fields.targetY << ' ';
    stream << ' ' << fields.cellX << ' ';
    stream << ' ' << fields.cellY << ' ';
    stream << ' ' << fields.dword4C << ' ';
    stream << ' ' << fields.dword50 << ' ';
}

void CC_THISCALL S4R_CGardenerRole_Dump(game::roles::settlers::CGardenerRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

bool CC_STDCALL S4R_CGardenerRole_TestCell(int x, int y, int searchType, uint8_t flag)
{
    return game::roles::settlers::CGardenerRole::TestCell(x, y, searchType, flag != 0);
}

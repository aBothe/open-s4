/**
 * @file CGardenerRole.cpp
 * @brief CGardenerRole (RTTI, vtable 0x5C72C8, role id 0xD = GARDENER), derived from ISelectableSettlerRole
 * @details
 *   `src/game/roles/settlers/CGardenerRole.cpp` (with `CGardenerRole.hpp`)
 *   Construct (0x44B5B0: ISelectableSettlerRole::Construct, the byte +0x30 (undefined in the original, stored as 0; BUGS.md row 138), the queue sentinel at +0x34, dword +0x38 = 0; hooked). Its stream constructor Load (0x44B730: ISelectableSettlerRole::Load 0x452CC0 first, the byte +0x30 from the stale stream slot (BUGS.md row 140), the queue sentinel, the vtable, the version 1 check (settler exception), the entries via `ReadEntityObject` and `EntityTaskList::PushBack`, byteC, and the ints +0x3C to +0x50; hooked). Not rebuilt: the EH cleanup frame of 0x44B730 (0x5B3413, it frees a partly read queue when a read throws). Original: the logic step, the goal handler, the destructor body 0x44B660 (called by address by the rebuilt scalar deleting destructor 0x44B640) and the save (see the .cpp header). Checked: checkrets 2156 hooks, 0 mismatches; seed trace dark-test (`1-dark-test.map`) 6/6 IDENTICAL with the hook skipped and on. The loader is not run in any test (no gardener save).
 */

/* CGardenerRole.cpp - CGardenerRole (CGardenerRole.hpp): 0x44B5B0 (Construct), 0x44B730 (Load), 0x44BFF0 (QueueStep, slot 9), 0x44BA10 (ResetQueue, slot 3),
   0x44BA70 (Start, slot 11), 0x44BAC0 (NewTask, slot 5), 0x44BAF0 (Release, slot 16), 0x44B620 (TypeId, slot 18) */
#include "game/objects/CDecoObject.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/simulation/CDecoObjects.hpp"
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
#include "msvc6_stream.h"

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
   7. The byte +0x0C (byteC) is a 16-bit value (its low byte).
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

    byteC = game::roles::ReadByteField(stream);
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

    uint8_t *skip = &byteC;
    while (*skip != 0) {
        MovingOf(settler).task = MovingOf(settler).task->next;
        *skip = static_cast<uint8_t>(*skip - 1);
    }
}

/* 0x44BA70 (thiscall, one argument: the settler; ret 4). Virtual slot 11: the settler gets this role's id, the flags, and
   the role's target and marks are cleared. */
void CGardenerRole::Start(game::simulation::ObjectBase *settler)
{
    word12 = settler->id;                                    /* ISettlerRole::word12: the settler's id (carrier field, same use) */
    settler->AddFlag(ObjectFlags::SettlerGoal | ObjectFlags::Bit16 | ObjectFlags::Bit17);
    settler->Reregister();

    fields.cellX = -1;
    fields.cellY = -1;
    fields.targetX = 0;
    fields.targetY = 0;
    fields.dword4C = 0;
    fields.dword50 = 0;
    word22 = 0;
}

/* 0x44BAC0 (thiscall, one argument: the settler; ret 4). Virtual slot 5: creates the task of the settler's kind (the
   settler's byte +0x20 high nibble) and initialises it through its slot 2 with (-1, 0). Returns the task. */
void *CGardenerRole::NewTask(game::simulation::ObjectBase *settler)
{
    int kind = static_cast<int>(static_cast<uint8_t>(settler->byte20) >> 4);
    void *task = S4R_CWalking_Create(0, kind);
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(task, 2))(task, -1, 0);
    return task;
}

/* 0x44BAF0 (thiscall, two arguments: the settler, the value; ret 8). Virtual slot 16, the release. When the role's target
   object (word22) is a deco object (kind 0x20) whose buildOver (+0x44) is 0, the object's slot 10 gives a value and the cell
   marks (0x40FC10) are set for its position; then the target word is cleared and the base release runs. */
void CGardenerRole::Release(game::simulation::ObjectBase *settler, int value)
{
    if (word22 != 0) {
        game::simulation::ObjectBase *obj = CObjectList::Instance()[word22];
        if (obj != nullptr && obj->kind == game::simulation::ObjectKind::DecoObject &&
            static_cast<game::simulation::CDecoObject *>(obj)->buildOver == static_cast<game::simulation::BuildOverRule>(0)) {
            int x = obj->pos.X();
            int y = obj->pos.Y();
            int result = ((int (CC_THISCALL *)(void *))VFUNC(obj, 10))(obj);
            game::simulation::CDecoObjects::Instance().SetCellMarks(x, y, obj->type, result);
        }
        word22 = 0;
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
        if (word22 != 0) {
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[word22];
            if (obj != nullptr) {
                ((void (CC_THISCALL *)(void *, int))VFUNC(obj, 8))(obj, 1);
                fields.cellX = -1;
                fields.cellY = -1;
                ClearSettlerCellBit20(settler);
            }
            word22 = 0;
        }
        ReleaseStep(settler);
        return;
    }
    if (state == 0x10) {
        ClearSettlerCellBit20(settler);
        fields.cellX = -1;
        fields.cellY = -1;
        const int kind = static_cast<int>(static_cast<uint8_t>(settler->byte20) >> 4);
        void *manager = *reinterpret_cast<void **>(0x0064F0C0u);
        ((void (CC_THISCALL *)(void *, int, int, int))VFUNC(manager, 4))(
            manager, settler->pos.X(), settler->pos.Y(), kind);
        ReleaseStep(settler);
        return;
    }
    /* the log line of the unknown task (cdecl: the format only) */
    ((void (CC_CDECL *)(const char *))0x004F69B0)(reinterpret_cast<const char *>(0x00629A44u));
}

}
}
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
    ((void (CC_THISCALL *)(void *))0x0044B660)(this);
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
    stream << ' ' << DumpTaskIndex(fields.queue.sentinel, count, word12) << ' ';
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

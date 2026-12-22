/* CDarkGardenerRole.cpp - CDarkGardenerRole (CDarkGardenerRole.hpp): 0x446FD0 (QueueStep, slot 9), 0x446BA0 (ResetQueue,
   slot 3), 0x446C00 (Start, slot 11), 0x446C50 (NewTask, slot 5), 0x446880 (TypeId, slot 18) */
#include "game/roles/SettlerRoleId.hpp"
#include "s4.h"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CDarkGardenerRole.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/MapPosition.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/CGameType.hpp"
#include "game/EntityAction.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/simulation/CObjectList.hpp"
#include "msvc6_stream.h"

using game::simulation::ObjectFlags;


/* the settler's fields the functions use (the settler object is larger than ObjectBase) */

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_458920(s, st) ((void (CC_THISCALL *)(void *, void *))0x00458920)(s, st) /* ret 4: ISettlerRole's dump (not rebuilt) */

namespace game {
namespace roles {
namespace settlers {

/* 0x446FD0 (thiscall, one argument: the settler; ret 4). The queue step: the current node moves to its next node; at the
   end of the list the node becomes the last one's next (or 0 without a list), then the logic step runs in both cases. */
void CDarkGardenerRole::QueueStep(game::simulation::ObjectBase *settler)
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

/* 0x446BA0 (thiscall, one argument: the settler; ret 4). Starts the settler's queue at this role's struct and skips the
   entries counted by the role's byte +0x0C. */
void CDarkGardenerRole::ResetQueue(game::simulation::ObjectBase *settler)
{
    settler->Reregister();

    if (fields.queueCount != 0) {
        static_cast<game::simulation::MovingEntity *>(settler)->word48 = 0xFFFF;
        MovingOf(settler).taskList = reinterpret_cast<game::tasks::EntityTaskList *>(
            &byte2C);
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

/* 0x446C00 (thiscall, one argument: the settler; ret 4). Virtual slot 11. The job reset comes first here (unlike the
   gardener's Start), then the settler's flags, the role's cell marks and counters, the target word and the settler id. */
void CDarkGardenerRole::Start(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
    settler->AddFlag(ObjectFlags::SettlerGoal | ObjectFlags::Bit16 | ObjectFlags::Bit17);

    fields.dword40 = -1;
    fields.dword44 = -1;
    fields.dword38 = 0;
    fields.dword3C = 0;
    fields.dword48 = 0;
    fields.dword4C = 0;
    word22 = 0;
    word12 = settler->id;
}

/* 0x446C50 (thiscall, one argument: the settler; ret 4). Virtual slot 5: the same as CGardenerRole::NewTask. */
void *CDarkGardenerRole::NewTask(game::simulation::ObjectBase *settler)
{
    int kind = static_cast<int>(static_cast<uint8_t>(settler->byte20) >> 4);
    void *task = S4R_CWalking_Create(0, kind);
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(task, 2))(task, -1, 0);
    return task;
}

/* 0x446880 (thiscall, no arguments; ret 0). Virtual slot 18: the role id. */
int CDarkGardenerRole::TypeId()
{
    return static_cast<int>(game::roles::SettlerRoleId::DARK_GARDENER);
}

/* 0x446C80 (thiscall, one argument: the settler; ret 4). Virtual slot 7: the state switch. The manager at 0x64F0C0 gets
   slot 3 with (x, y, 0) of the settler's position in every path that reaches it; 0x40E730 and 0x40E8D0 are the cell calls
   of the deco manager 0x682A38 (both ret 0x14, five arguments; the sixth push of the original is the saved ebp). */
void CDarkGardenerRole::StateSwitch(game::simulation::ObjectBase *settler)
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
    if (state != 0x10) {
        /* the log line of the unknown state (cdecl: the format, then the state) */
        ((void (CC_CDECL *)(const char *, ...))0x004F69B0)(reinterpret_cast<const char *>(0x00629500u), static_cast<int>(state));
        return;
    }

    bool hit = false;
    if (fields.dword40 != -1) {
        hit = ((uint8_t (CC_THISCALL *)(void *, int, int, int, int, int))0x0040E730)(
                  reinterpret_cast<void *>(0x00682A38), fields.dword40, fields.dword44, 0xD8, 0, 0) != 0;
        if (hit) {
            ((void (CC_THISCALL *)(void *, int, int, int, int, int))0x0040E8D0)(
                reinterpret_cast<void *>(0x00682A38), fields.dword40, fields.dword44, 0xD8, 1, 1);
        }
    }

    void *manager = *reinterpret_cast<void **>(0x0064F0C0u);
    ((void (CC_THISCALL *)(void *, int, int, int))VFUNC(manager, 3))(
        manager, settler->pos.X(), settler->pos.Y(), 0);
    if (hit) {
        fields.dword40 = -1;
        fields.dword44 = -1;
    }
    ReleaseStep(settler);
}

}
}
}

CC_THISCALL void S4R_CDarkGardenerRole_QueueStep(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_THISCALL void S4R_CDarkGardenerRole_ResetQueue(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->ResetQueue(settler);
}

CC_THISCALL void S4R_CDarkGardenerRole_Start(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->Start(settler);
}

CC_THISCALL void *S4R_CDarkGardenerRole_NewTask(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    return self->NewTask(settler);
}

CC_THISCALL int S4R_CDarkGardenerRole_TypeId(game::roles::settlers::CDarkGardenerRole *self)
{
    return self->TypeId();
}

/* the six neighbour steps (dx, dy) of the logic step's search: the original's table at 0x66E6F0 (read at the byte before and at each
   4-byte entry) in the order of its loop */
static const int8_t kGardenerNeighbour[6][2] = {{1, 0}, {1, 1}, {0, 1}, {-1, 0}, {-1, -1}, {0, -1}};

/* 0x446D80 (thiscall, one argument: the settler; ret 4; virtual slot 10): the logic step. The settler's cursor is set from its
   task record (0x459020). The state byte +4 (7, 16, 17 and 31 are handled, the others log "TakeJob unknown task"):
   7 walks the settler by the task's step (the target advances by stepX and stepY) and makes the role's state 6; 16 looks for a
   free neighbour cell of the target (the six neighbours of the table at 0x66E6F0) and turns the settler to it; 17 registers a
   random delay of 1 to 16; 31 counts the job steps and releases (the counter at +0x48 above 0x38 runs 0x447160). */
void game::roles::settlers::CDarkGardenerRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);

    switch ((int)(int8_t)state) {
    case 7: {                                                     /* 0x446ED2 */
        MovingOf(settler).frame = 1;
        if (stepX > 0 || stepY > 0)
            SetTargetPos(settler, stepX, stepY);
        uint32_t delta = (static_cast<uint32_t>(static_cast<int32_t>(stepY)) << 16)
                       + static_cast<uint32_t>(static_cast<int32_t>(stepX));
        targetPos = targetPos.Plus(delta);
        WalkSettler(settler, static_cast<int>(targetPos), 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    }

    case 16: {                                                    /* 0x446DEC */
        ClearTargetCell();
        bool found = false;
        int tx = 0;
        int ty = 0;
        for (int i = 0; i < 6 && !found; ++i) {
            int x = settler->pos.X() + kGardenerNeighbour[i][0];
            int y = settler->pos.Y() + kGardenerNeighbour[i][1];
            /* 0x447190 (stdcall-like: x, y, flag; ret 0xC; ecx not read) and the cell test 0x40E730 (ret 0x14) */
            if (((uint8_t (CC_THISCALL *)(void *, int, int, int))0x00447190)(this, x, y, 0) != 0 &&
                ((uint8_t (CC_THISCALL *)(void *, int, int, int, int, int))0x0040E730)(
                    reinterpret_cast<void *>(0x00682A38), x, y, 0xD8, 0, 0) != 0) {
                found = true;
                tx = x;
                ty = y;
            }
        }
        if (!found) {
            settler->RegisterForLogicUpdate(1);
            return;
        }
        fields.dword44 = ty;
        fields.dword40 = tx;
        uint32_t spos = static_cast<uint32_t>(static_cast<int>(settler->pos));
        uint32_t target = (static_cast<uint32_t>(ty) << 16) + static_cast<uint32_t>(tx);
        int sx = static_cast<int>(spos & 0xFFFFu);
        int sy = static_cast<int>(static_cast<int32_t>(spos) >> 16);
        int dx = static_cast<int>(target & 0xFFFFu) - sx;
        int dy = static_cast<int>(static_cast<int32_t>(target) >> 16) - sy;
        MovingOf(settler).heading = game::map::HexDirection(dx, dy);
        MovingOf(settler).action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate((int)duration);
        return;
    }

    case 17:                                                      /* 0x446DB6: a random delay of 1 to 16 */
        MovingOf(settler).action = game::EntityAction::None;
        settler->RegisterForLogicUpdate((int)(game::CGameType::Running().random.Next() & 0xF) + 1);
        return;

    case 31: {                                                    /* 0x446F3B */
        if (((uint8_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x00447230)(this, settler) != 0) {
            settler->RegisterForLogicUpdate(1);
            return;
        }
        fields.dword4C += 0x40;
        int count = fields.dword48 + 1;
        fields.dword48 = count;
        if (count > 0x38) {
            ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x00447160)(this, settler);
            return;
        }
        MovingOf(settler).frame = 0;
        ReleaseStep(settler);
        return;
    }

    default:
        ((void (CC_CDECL *)(const char *, ...))0x004F69B0)(reinterpret_cast<const char *>(0x00629538u));
        return;
    }
}

/* 0x447020 (thiscall, two arguments: the settler, the event; ret 8; virtual slot 14): the goal handler. Event 0xD: the event's
   data go to the role's slot 32 (with the role's byte +0x2C). Event 0x11: the target cell mark is cleared; with type 0xD and
   data0 without the bits 0 and 1 the target is set (data1 as the position; bit 2 gives word 0xF1, else 0xA0 and the target
   words are set), and GoalTable::Send goes with the settler's race index. Other events: unless the settler has EventHandled,
   they are logged and the settler is registered for one step. */
void game::roles::settlers::CDarkGardenerRole::HandleEvent(game::simulation::ObjectBase *settler, game::tasks::CEntityEvent *ev)
{
    if (ev->event == 0xD) {                                       /* 0x447126 */
        ((void (CC_CDECL *)(const char *, ...))0x004F69B0)(reinterpret_cast<const char *>(0x00629560u));
        ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, void *, int, int, int))VFUNC(this, 32))(
            this, settler, &byte2C, ev->data1, ev->data2, ev->data0);
        return;
    }

    if (ev->event == 0x11) {                                      /* 0x44706A */
        if (fields.dword40 != -1)        /* here the two -1 stores are skipped too */
            ClearTargetCell();
        if (ev->type != 0xD)
            return;
        int data0 = ev->data0;
        int data1 = ev->data1;
        if ((data0 & 3) != 0) {                                   /* 0x447112: queue and patrol flags are not handled */
            ((void (CC_CDECL *)(const char *, ...))0x004F69B0)(reinterpret_cast<const char *>(0x006295B0u));
            return;
        }
        uint16_t word;
        if ((data0 & 4) != 0) {                                   /* 0x4470AD */
            SetTarget(settler, data1);
            word = 0xF1;
        } else {                                                  /* 0x4470C3 */
            SetTarget(settler, data1);
            fields.dword38 = data1 & 0xFFFF;
            fields.dword3C = data1 >> 16;
            fields.dword4C = 0;
            fields.dword48 = 0;
            word = 0xA0;
        }
        game::roles::GoalTable::Send(settler, settler->RaceIndex(), word);   /* 0x4470EF */
        return;
    }

    if (settler->HasFlag(game::simulation::ObjectFlags::EventHandled))   /* 0x447152 */
        return;
    ((void (CC_CDECL *)(const char *, ...))0x004F69B0)(reinterpret_cast<const char *>(0x00629600u), (unsigned)ev->event);
    settler->RegisterForLogicUpdate(1);
}

/* 0x447020 helper: the target cell mark (bit 5 of the cell's flags, at dword40 and dword44) is cleared when set, then both
   words are -1 (the callers test them). */
void game::roles::settlers::CDarkGardenerRole::ClearTargetCell()
{
    if (fields.dword40 != -1) {
        game::map::Landscape land = game::map::Landscape::Get();
        uint8_t *cell = land.CellFlags() + land.Size() * fields.dword44 + fields.dword40;
        *cell &= 0xDF;
    }
    fields.dword40 = -1;
    fields.dword44 = -1;
}

CC_THISCALL void S4R_CDarkGardenerRole_StateSwitch(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->StateSwitch(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkGardenerRole_LogicUpdate(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkGardenerRole_HandleEvent(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler, game::tasks::CEntityEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP();
}

/* 0x446890 (thiscall, no arguments; ret 0; virtual slot 0): the global at 0x006294DC */
int32_t game::roles::settlers::CDarkGardenerRole::ReturnGlobal6294DC()
{
    return GAME_VAR(int32_t, 0x006294DC);
}

int32_t CC_THISCALL S4R_CDarkGardenerRole_ReturnGlobal6294DC(game::roles::settlers::CDarkGardenerRole *self)
{
    const int32_t result = self->ReturnGlobal6294DC();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4468A0 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. The body
   0x4467E0 (the original destructor, with its EH frame) is called by its address; the object is freed only with bit 0. */
game::roles::settlers::CDarkGardenerRole *game::roles::settlers::CDarkGardenerRole::ScalarDeleting(unsigned flags)
{
    ((void (CC_THISCALL *)(void *))0x004467E0)(this);
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

CC_THISCALL game::roles::settlers::CDarkGardenerRole *S4R_CDarkGardenerRole_ScalarDeleting(game::roles::settlers::CDarkGardenerRole *self, unsigned flags)
{
    game::roles::settlers::CDarkGardenerRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace {

/* the tasks of a queue, as the dump walks them (0x446A10, 0x44B880): each node's record gets its slot 1 (the dump) with the
   stream, in list order; the head is the list's sentinel */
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

/* 0x446A10 (thiscall, one argument: the stream; ret 4; virtual slot 1). The base dump runs first; then the fields, each as
   ' ' value ' ': 1 (unsigned), the queue count (+0x34, unsigned), the queue's tasks, the index (int), and the dwords +0x38,
   +0x3C, +0x40, +0x44, +0x48 and +0x4C (int). */
void game::roles::settlers::CDarkGardenerRole::Dump(msvc6::OStream &stream)
{
    ORIG_458920(this, &stream);
    stream << ' ' << 1u << ' ';
    const unsigned count = static_cast<unsigned>(fields.queueCount);
    stream << ' ' << count << ' ';
    game::tasks::EntityTaskNode *head = static_cast<game::tasks::EntityTaskNode *>(fields.queueList);
    DumpQueueTasks(head, stream);
    stream << ' ' << DumpTaskIndex(head, count, word12) << ' ';
    stream << ' ' << fields.dword38 << ' ';
    stream << ' ' << fields.dword3C << ' ';
    stream << ' ' << fields.dword40 << ' ';
    stream << ' ' << fields.dword44 << ' ';
    stream << ' ' << fields.dword48 << ' ';
    stream << ' ' << fields.dword4C << ' ';
}

void CC_THISCALL S4R_CDarkGardenerRole_Dump(game::roles::settlers::CDarkGardenerRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

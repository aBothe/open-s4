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

using game::simulation::ObjectFlags;


/* the settler's fields the functions use (the settler object is larger than ObjectBase) */

/* original functions still called (their stack cleanup as in the disassembly) */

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

CC_THISCALL void S4R_CDarkGardenerRole_StateSwitch(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->StateSwitch(settler);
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

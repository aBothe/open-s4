/* CDarkGardenerRole.cpp - CDarkGardenerRole (CDarkGardenerRole.hpp): 0x446FD0 (QueueStep, slot 9), 0x446BA0 (ResetQueue,
   slot 3), 0x446C00 (Start, slot 11), 0x446C50 (NewTask, slot 5), 0x446880 (TypeId, slot 18) */
#include "s4.h"
#include "game/roles/settlers/CDarkGardenerRole.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/ObjectBase.hpp"

#define DARK_GARDENER_ROLE_ID   0xE        /* the role id (RoleCatalog: DARK_GARDENER) */
#define DARK_GARDENER_START_FLAGS 0x32000  /* the settler flags Start sets (the original's `or eax, 0x32000`) */

/* the settler's fields the functions use (the settler object is larger than ObjectBase) */
#define SETTLER_QUEUE_REF      0x58        /* settler +0x58: the queue struct of the role (&role + 0x2C) */
#define SETTLER_QUEUE_NODE     0x5C        /* settler +0x5C: the current node of the queue */
#define SETTLER_MARK_WORD      0x48        /* settler +0x48: a word set to 0xFFFF by ResetQueue (not named further) */
#define ROLE_BYTE_SKIP         0x0C        /* role +0x0C (ISettlerRole padC): the number of queue entries ResetQueue skips */
#define ROLE_QUEUE_STRUCT      0x2C        /* role +0x2C: the queue struct (its flag byte is ISettlerRole::byte2C) */

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_526010(s)    ((void (CC_CDECL *)(void *))0x00526010)(s)           /* cdecl, one argument: the settler; the job reset (not identified) */
#define ORIG_5257F0(a, k) ((void *(CC_CDECL *)(int, int))0x005257F0)(a, k)     /* cdecl (0, kind): the task object's factory (not identified) */

namespace game {
namespace roles {
namespace settlers {

/* 0x446FD0 (thiscall, one argument: the settler; ret 4). The queue step: the current node moves to its next node; at the
   end of the list the node becomes the last one's next (or 0 without a list), then the logic step runs in both cases. */
void CDarkGardenerRole::QueueStep(game::simulation::ObjectBase *settler)
{
    char *s = reinterpret_cast<char *>(settler);

    uint32_t *node = *reinterpret_cast<uint32_t **>(s + SETTLER_QUEUE_NODE);
    uint32_t *next = reinterpret_cast<uint32_t *>(node[0]);
    *reinterpret_cast<uint32_t **>(s + SETTLER_QUEUE_NODE) = next;

    uint32_t *queue = *reinterpret_cast<uint32_t **>(s + SETTLER_QUEUE_REF);
    uint32_t *tail = reinterpret_cast<uint32_t *>(queue[1]); /* the list sentinel (queueList) */
    if (next == tail) {
        /* bug of the original kept: the queue pointer is dereferenced above (queue[1]), so the null test below can never
           be false: a settler without a queue crashes in the read of queue[1] */
        if (queue != nullptr)
            *reinterpret_cast<uint32_t **>(s + SETTLER_QUEUE_NODE) = reinterpret_cast<uint32_t *>(tail[0]);
        else
            *reinterpret_cast<uint32_t **>(s + SETTLER_QUEUE_NODE) = nullptr;
    }
    LogicStep(settler);
}

/* 0x446BA0 (thiscall, one argument: the settler; ret 4). Starts the settler's queue at this role's struct and skips the
   entries counted by the role's byte +0x0C. */
void CDarkGardenerRole::ResetQueue(game::simulation::ObjectBase *settler)
{
    char *s = reinterpret_cast<char *>(settler);
    ORIG_526010(settler);

    if (fields.queueCount != 0) {
        *reinterpret_cast<uint16_t *>(s + SETTLER_MARK_WORD) = 0xFFFF;
        *reinterpret_cast<uint8_t **>(s + SETTLER_QUEUE_REF) =
            reinterpret_cast<uint8_t *>(this) + ROLE_QUEUE_STRUCT;
    }

    void *ref = *reinterpret_cast<void **>(s + SETTLER_QUEUE_REF);
    if (ref != nullptr) {
        uint32_t *sentinel = *reinterpret_cast<uint32_t **>(reinterpret_cast<char *>(ref) + 4);
        *reinterpret_cast<uint32_t **>(s + SETTLER_QUEUE_NODE) = reinterpret_cast<uint32_t *>(sentinel[0]);
    } else {
        *reinterpret_cast<uint32_t **>(s + SETTLER_QUEUE_NODE) = nullptr;
    }

    uint8_t *skip = reinterpret_cast<uint8_t *>(this) + ROLE_BYTE_SKIP;
    while (*skip != 0) {
        uint32_t *node = *reinterpret_cast<uint32_t **>(s + SETTLER_QUEUE_NODE);
        *reinterpret_cast<uint32_t **>(s + SETTLER_QUEUE_NODE) = reinterpret_cast<uint32_t *>(node[0]);
        *skip = static_cast<uint8_t>(*skip - 1);
    }
}

/* 0x446C00 (thiscall, one argument: the settler; ret 4). Virtual slot 11. The job reset comes first here (unlike the
   gardener's Start), then the settler's flags, the role's cell marks and counters, the target word and the settler id. */
void CDarkGardenerRole::Start(game::simulation::ObjectBase *settler)
{
    ORIG_526010(settler);
    settler->field14 |= DARK_GARDENER_START_FLAGS;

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
    void *task = ORIG_5257F0(0, kind);
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(task, 2))(task, -1, 0);
    return task;
}

/* 0x446880 (thiscall, no arguments; ret 0). Virtual slot 18: the role id. */
int CDarkGardenerRole::TypeId()
{
    return DARK_GARDENER_ROLE_ID;
}

}
}
}

CC_THISCALL void S4R_CDarkGardenerRole_QueueStep(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
    __asm__ __volatile__("" ::: "memory"); /* no tail jump: the thunk must end in its own ret N (checkrets) */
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

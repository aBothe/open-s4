/**
 * @file CGardenerRole.cpp
 * @brief CGardenerRole (RTTI, vtable 0x5C72C8, role id 0xD = GARDENER), derived from ISelectableSettlerRole
 * @details
 *   `src/game/roles/settlers/CGardenerRole.cpp` (with `CGardenerRole.hpp`)
 *   Construct (0x44B5B0: ISelectableSettlerRole::Construct, the byte +0x30 (undefined in the original, stored as 0; BUGS.md row 138), the queue sentinel at +0x34, dword +0x38 = 0; hooked). Its stream constructor Load (0x44B730: ISelectableSettlerRole::Load 0x452CC0 first, the byte +0x30 from the stale stream slot (BUGS.md row 140), the queue sentinel, the vtable, the version 1 check (settler exception), the entries via `ReadEntityObject` and `PushBackEntity` (ISettlerRole.hpp; the list helper 0x447470 and the node helper 0x4474D0 stay original and are not called by the rebuilt code), byteC, and the ints +0x3C to +0x50; hooked). Not rebuilt: the EH cleanup frame of 0x44B730 (0x5B3413, it frees a partly read queue when a read throws). Original: the logic step, the goal handler, the destructor and the save (see the .cpp header). Checked: checkrets 2156 hooks, 0 mismatches; seed trace dark-test (`1-dark-test.map`) 6/6 IDENTICAL with the hook skipped and on. The loader is not run in any test (no gardener save).
 */

/* CGardenerRole.cpp - CGardenerRole (CGardenerRole.hpp): 0x44B5B0 (Construct), 0x44B730 (Load), 0x44BFF0 (QueueStep, slot 9), 0x44BA10 (ResetQueue, slot 3),
   0x44BA70 (Start, slot 11), 0x44BAC0 (NewTask, slot 5), 0x44BAF0 (Release, slot 16), 0x44B620 (TypeId, slot 18) */
#include "game/roles/SettlerRoleId.hpp"
#include "s4.h"
#include "game/roles/settlers/CGardenerRole.hpp"
#include "game/roles/settlers/SettlerConstants.hpp"
#include "game/ObjectIds.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/ObjectBase.hpp"

#define GARDENER_START_FLAGS   0x32000    /* the settler flags Start sets (the original's `or edx, 0x32000`) */

/* the settler's fields the gardener's functions use (the settler object is larger than ObjectBase) */
#define SETTLER_MARK_WORD      0x48       /* settler +0x48: a word set to 0xFFFF by ResetQueue (not named further) */
#define ROLE_BYTE_SKIP         0x0C       /* role +0x0C (ISettlerRole byteC): the number of queue entries ResetQueue skips */

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_526010(s)  ((void (CC_CDECL *)(void *))0x00526010)(s)            /* cdecl, one argument: the settler; the job reset (not identified) */
#define ORIG_5257F0(a, k) ((void *(CC_CDECL *)(int, int))0x005257F0)(a, k)    /* cdecl (0, kind): the task object's factory (not identified) */
#define ORIG_40FC10(x, y, w, v) ((void (CC_THISCALL *)(void *, int, int, int, int))0x0040FC10)((void *)0x00682A38, x, y, w, v) /* ret 0x10: the cell marks of the object; this = 0x682A38 */

namespace game {
namespace roles {
namespace settlers {

/* 0x44B5B0 (thiscall, no arguments; ret 0; returns this) */
CGardenerRole *CGardenerRole::Construct()
{
    ISelectableSettlerRole::Construct();
    char *s = reinterpret_cast<char *>(this);
    /* the original copies the byte [esp+0x07] of its own frame into +0x30; no instruction writes that slot, so the value is
       undefined (BUGS.md row 138). The rebuild stores 0. */
    fields.queueFlag = 0;
    void *sentinel = InitListSentinel(game_new(0x20));
    fields.queueList = sentinel;
    fields.queueCount = 0;
    *(void **)s = (void *)0x005C72C8;
    return this;
}

/* 0x44B730 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor. The order of the original:
   1. ISelectableSettlerRole::Load (0x452CC0).
   2. The byte +0x30 is copied from the stream argument's stack slot, which no instruction writes: the low byte of the stream
      pointer (BUGS.md row 140; the rebuild reads the low byte of the stream's address, the same value).
   3. The queue: the sentinel of 0x20 bytes (the original's 0x4474D0 with two null arguments), the count +0x38 = 0.
   4. The vtable 0x5C72C8.
   5. The version (unsigned) must be 1, else the settler exception (ThrowSettlerLoadError).
   6. The count (unsigned): for each entry, the object of the persistence registry as an EntityTask, inserted after the
      sentinel (0x447470, the same as the thief's list), the count +0x38 goes up by one.
   7. The byte +0x0C (byteC) is a 16-bit value (its low byte).
   8. The ints +0x3C, +0x40, +0x44, +0x48, +0x4C and +0x50 (targetX, targetY, cellX, cellY, dword4C, dword50). */
CGardenerRole &CGardenerRole::Load(msvc6::IStream &stream)
{
    ISelectableSettlerRole::Load(stream);
    fields.queueFlag = (uint8_t)(uintptr_t)&stream; /* bug of the original kept (BUGS.md row 140) */

    fields.queueList = InitListSentinel(game_new(0x20));
    fields.queueCount = 0;
    *reinterpret_cast<void **>(this) = (void *)0x005C72C8;

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        game::roles::ThrowSettlerLoadError();

    unsigned count = 0;
    stream >> &count;
    for (unsigned i = 0; i < count; ++i) {
        void *entity = game::roles::ReadEntityObject(stream);
        game::roles::PushBackEntity(fields.queueList, entity);
        ++fields.queueCount;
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

/* 0x44BA10 (thiscall, one argument: the settler; ret 4). Starts the settler's queue at this role's list and skips the
   entries counted by the role's byte +0x0C. */
void CGardenerRole::ResetQueue(game::simulation::ObjectBase *settler)
{
    char *s = reinterpret_cast<char *>(settler);
    ORIG_526010(settler);

    if (fields.queueCount != 0) {
        *reinterpret_cast<uint16_t *>(s + SETTLER_MARK_WORD) = 0xFFFF;
        *reinterpret_cast<uint8_t **>(s + SETTLER_QUEUE_REF) = &fields.queueFlag;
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

/* 0x44BA70 (thiscall, one argument: the settler; ret 4). Virtual slot 11: the settler gets this role's id, the flags, and
   the role's target and marks are cleared. */
void CGardenerRole::Start(game::simulation::ObjectBase *settler)
{
    word12 = settler->id;                                    /* ISettlerRole::word12: the settler's id (carrier field, same use) */
    settler->field14 |= GARDENER_START_FLAGS;
    ORIG_526010(settler);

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
    void *task = ORIG_5257F0(0, kind);
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(task, 2))(task, -1, 0);
    return task;
}

/* 0x44BAF0 (thiscall, two arguments: the settler, the value; ret 8). Virtual slot 16, the release. When the role's target
   object (word22) is a deco object (kind 0x20) whose byte +0x44 is clear, the object's slot 10 gives a value and the cell
   marks (0x40FC10) are set for its position; then the target word is cleared and the base release runs. */
void CGardenerRole::Release(game::simulation::ObjectBase *settler, int value)
{
    if (word22 != 0) {
        game::simulation::ObjectBase *obj = g_objects[word22];
        if (obj != nullptr && obj->kind == game::simulation::ObjectKind::DecoObject &&
            *(reinterpret_cast<uint8_t *>(obj) + 0x44) == 0) {
            int x = obj->pos & 0xFFFF;
            int y = obj->pos >> 16;
            int result = ((int (CC_THISCALL *)(void *))VFUNC(obj, 10))(obj);
            ORIG_40FC10(x, y, obj->word0C, result);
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

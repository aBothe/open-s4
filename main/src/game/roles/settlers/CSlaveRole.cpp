/* CSlaveRole.cpp - CSlaveRole (CSlaveRole.hpp): 0x45A270 (Construct), 0x45A2C0 (ScalarDelete), 0x45A2B0 (TypeId),
   0x45A2A0 (Kind), 0x45A420 (CleanWalk, slot 3), 0x45A470 (CreateWalk, slot 5), 0x45A430 (Reset, slot 11),
   0x45B050 (Slot15), 0x45AFA0 (Release, slot 16), 0x45AD90 (IsFree, slot 19), 0x45A600 (LogicStep, slot 10).
   Rebuilt: slot 1 0x45A390 (the debug dump), slot 7 0x45A4A0 (the state switch), slot 8 0x45A570 (the counter step),
   slot 9 0x45A840 (the release step on the +0x5C cursor), slot 10 0x45A600 (the logic step, a jump table; its state 24
   part is ReleaseTarget, and the flying entity case calls the original 0x470230, a boundary).
   Not rebuilt (original code, see CSlaveRole.hpp): slot 14 0x45A890 (the event switch),
   slot 33 0x45ADB0 (a large function over the target's data).
   The base constructor 0x4586C0 and the base destructor 0x45A2E0 (ISettlerRole) and 0x45B090 (unknown, see Release)
   are called as they are. */
#include "s4.h"
#include "msvc6_stream.h"
#include "game/roles/settlers/CSlaveRole.hpp"
#include "game/roles/settlers/SettlerConstants.hpp"
#include "game/ObjectIds.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/MovingEntity.hpp"
#include "game/CObjectManager.hpp"
#include "game/roles/GoalTable.hpp"
#include "util/HexDistance.hpp"

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_45A2E0  ((void (CC_THISCALL *)(void *))0x0045A2E0)   /* ret 0: the ISettlerRole destructor body (vtable 0x5C67A8) */
#define ORIG_45B090  ((void (CC_THISCALL *)(void *))0x0045B090)   /* ret 0: not known yet, called first by Release */
#define ORIG_4F69B0  S4R_Trace                                    /* ret: the trace printf (0x4F69B0) */
#define ORIG_470230  ((void (CC_THISCALL *)(void *, int))0x00470230)  /* ret 4: the flying entity's task for the settler id (SEH, not rebuilt yet) */

#define SLAVE_VTABLE       0x005C9504   /* the vtable the constructor stores (the object's +0x00) */
#define SLAVE_TYPE_ID      GAME_VAR(int, 0x0062BF14)  /* the role's type id (slot 0) */
#define SLAVE_KIND         0x11                        /* the slave's kind number (slot 18) */
#define SLAVE_TEXT_FREEING ((const char *)0x0062BF60)  /* "SlaveRole: Freeing %i from %i" */

#define SLAVE_WALK_NOTHING 0xFFFFFFFF   /* the -1 of the constructor and Reset (+0x2C, +0x30) */

/* the state 0x1B of the role (+0x04); its meaning is not known. CShamanRole.cpp uses the same value. */
#define ROLE_STATE_1B      0x1B

/* the object table (0x738A4C) entry of the object of id: its virtual slot 16 takes the settler's id (the release) */
#define OBJECT_VT_RELEASE  16   /* 0x40: one argument (the settler's id); the same slot CShamanRole::Release calls */

namespace game {
namespace roles {
namespace settlers {

/* 0x45A270 (thiscall, no arguments; ret 0; returns this) */
CSlaveRole *CSlaveRole::Construct()
{
    game::roles::ISettlerRole::Construct();
    *reinterpret_cast<uintptr_t *>(this) = SLAVE_VTABLE;
    Dword2C() = SLAVE_WALK_NOTHING;
    field30 = -1;
    field34 = 0;
    return this;
}

/* 0x45A2F0 (thiscall, one argument: the stream; ret 4; returns this). Steps, as the original:
   1. The base loader ISettlerRole::Load (0x458710) on this and the stream.
   2. The vtable 0x5C9504 at +0.
   3. The version (unsigned) must be 1, else the settler exception (ThrowSettlerLoadError).
   4. The ints +0x2C, +0x30 and +0x34 from the stream. */
CSlaveRole &CSlaveRole::Load(msvc6::IStream &stream)
{
    game::roles::ISettlerRole::Load(stream);
    *reinterpret_cast<uintptr_t *>(this) = SLAVE_VTABLE;

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        game::roles::ThrowSettlerLoadError();

    stream >> reinterpret_cast<int *>(&Dword2C());
    stream >> reinterpret_cast<int *>(&field30);
    stream >> reinterpret_cast<int *>(&field34);
    return *this;
}

/* the base dump 0x458920 (thiscall, one argument: the stream; ret 4), called as it is (not hooked) */
#define ORIG_458920  ((void (CC_THISCALL *)(void *, void *))0x00458920)

/* 0x45A390 (thiscall, one argument: the stream; ret 4): slot 1, the debug dump. The original writes " 1 " (the version),
   then the three fields +0x2C, +0x30 and +0x34 as ints, each followed by a space. */
void CSlaveRole::Dump(msvc6::OStream &stream)
{
    ORIG_458920(this, &stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (int)(Dword2C()) << (char)(' ');
    s << (char)(' ') << (int)(field30) << (char)(' ');
    s << (char)(' ') << (int)(field34) << (char)(' ');
}

/* 0x45A2C0 (thiscall, one argument: the flags; ret 4) */
CSlaveRole *CSlaveRole::ScalarDelete(unsigned flags)
{
    ORIG_45A2E0(this);
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x45A2B0 (thiscall; ret 0) */
int CSlaveRole::TypeId()
{
    return SLAVE_TYPE_ID;
}

/* 0x45A2A0 (thiscall; ret 0) */
int CSlaveRole::Kind()
{
    return SLAVE_KIND;
}

/* 0x45A420 (thiscall, one argument: the settler; ret 4): the walk's cleanup, the settler is passed as the walk */
void CSlaveRole::CleanWalk(game::simulation::ObjectBase *settler)
{
    reinterpret_cast<game::movement::CWalking *>(settler)->Reregister();
}

/* 0x45A470 (thiscall, one argument: the settler; ret 4; returns the walk) */
game::movement::CWalking *CSlaveRole::CreateWalk(game::simulation::ObjectBase *settler)
{
    int kind = (uint8_t)settler->byte20 >> 4;
    game::movement::CWalking *walk = game::movement::CWalking::Create(0, kind);
    ((void (CC_THISCALL *)(void *, int, int))VFUNC(walk, 2))(walk, -1, 0);
    return walk;
}

/* 0x45A430 (thiscall, one argument: the settler; ret 4) */
void CSlaveRole::Reset(game::simulation::ObjectBase *settler)
{
    CleanWalk(settler);
    Dword2C() = SLAVE_WALK_NOTHING;
    field30 = -1;
    field34 = 0;
}

/* 0x45B050 (thiscall, one argument; ret 4). The argument is not read by the original. */
uint8_t CSlaveRole::Slot15(int unused)
{
    (void)unused;
    return 0;
}

/* 0x45AD90 (thiscall; ret 0) */
int CSlaveRole::IsFree()
{
    if (word20 != 0)
        return 0;
    if (state == ROLE_STATE_1B)
        return 0;
    return 1;
}

/* 0x45AFA0 (thiscall, two arguments: the settler, the value; ret 8). Returns 0 (the original's xor al, al). */
uint8_t CSlaveRole::Release(game::simulation::ObjectBase *settler, int value)
{
    (void)value;
    ORIG_45B090(this);
    if (word20 != 0) {
        ORIG_4F69B0(SLAVE_TEXT_FREEING, (int)settler->id, (int)word20);
        game::simulation::ObjectBase *target = g_objects[word20];
        if (target != nullptr)
            ((void (CC_THISCALL *)(void *, int))VFUNC(target, OBJECT_VT_RELEASE))(target, (int)settler->id);
    }
    return 0;
}

/* the two dwords and the +0x2C word of the role (see the header) */
int32_t &CSlaveRole::Dword2C()
{
    return *reinterpret_cast<int32_t *>(reinterpret_cast<char *>(this) + 0x2C);
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL game::roles::settlers::CSlaveRole *S4R_CSlaveRole_Ctor(game::roles::settlers::CSlaveRole *self)
{
    auto result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::settlers::CSlaveRole *S4R_CSlaveRole_ScalarDelete(game::roles::settlers::CSlaveRole *self, unsigned flags)
{
    auto result = self->ScalarDelete(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSlaveRole_TypeId(game::roles::settlers::CSlaveRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSlaveRole_Kind(game::roles::settlers::CSlaveRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSlaveRole_CleanWalk(game::roles::settlers::CSlaveRole *self, game::simulation::ObjectBase *settler)
{
    self->CleanWalk(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::movement::CWalking *S4R_CSlaveRole_CreateWalk(game::roles::settlers::CSlaveRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->CreateWalk(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSlaveRole_Reset(game::roles::settlers::CSlaveRole *self, game::simulation::ObjectBase *settler)
{
    self->Reset(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CSlaveRole_Slot15(game::roles::settlers::CSlaveRole *self, int unused)
{
    auto result = self->Slot15(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSlaveRole_IsFree(game::roles::settlers::CSlaveRole *self)
{
    auto result = self->IsFree();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CSlaveRole_Release(game::roles::settlers::CSlaveRole *self, game::simulation::ObjectBase *settler, int value)
{
    auto result = self->Release(settler, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45A390 (thiscall, one argument: the stream; ret 4) */
CC_THISCALL void S4R_CSlaveRole_Dump(game::roles::settlers::CSlaveRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

namespace game {
namespace roles {
namespace settlers {

/* 0x45A4A0 (thiscall, one argument: the target object; ret 4): slot 7, the state switch on the role's state (+0x04).
   The target's fields are read as they are used here: +0x45 (a byte), +0x58 (a pointer to a record whose +4 points to a
   dword) and +0x5C (a dword, also used as a pointer in state 16). Slot 33 decides in states 2 and 16. */
void CSlaveRole::StateSwitch(game::simulation::ObjectBase *target)
{
    uint8_t *t = reinterpret_cast<uint8_t *>(target);
    switch (state) {
    case 2: /* 0x45A513 */
        if (((uint8_t (CC_THISCALL *)(void *, void *))VFUNC(this, 33))(this, target) != 0) {
            void *record = *reinterpret_cast<void **>(t + 0x58);
            if (record != nullptr) {
                void *inner = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(record) + 4);
                *reinterpret_cast<uint32_t *>(t + 0x5C) = *reinterpret_cast<uint32_t *>(inner);
            } else {
                *reinterpret_cast<uint32_t *>(t + 0x5C) = 0;
            }
            ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 10))(this, target);
        } else {
            target->SetTaskByManager(0x1F);
        }
        return;
    case 6: /* 0x45A4FE */
        t[0x45] = 0;
        ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 4))(this, target);
        return;
    case 16: /* 0x45A4BB */
        ORIG_45B090(this);
        if (((uint8_t (CC_THISCALL *)(void *, void *))VFUNC(this, 33))(this, target) != 0) {
            void *pointer = *reinterpret_cast<void **>(t + 0x5C);
            *reinterpret_cast<uint32_t *>(t + 0x5C) = *reinterpret_cast<uint32_t *>(pointer);
            ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 9))(this, target);
        } else {
            ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 9))(this, target);
            target->SetTaskByManager(1);
        }
        return;
    default:
        return;
    }
}

/* 0x45A570 (thiscall, one argument: the settler; ret 4): slot 8, a jump table on the role's state (+0x04) for the states
   13..22. The original index table maps 13 and 16 to the first case, 21 to the second, 22 to the third; the rest return.
   The settler's byte +0x24 is read and written as a byte (its owner is not named yet). Division by a zero byte +7 faults
   as the original's idiv does. */
void CSlaveRole::CounterStep(game::simulation::ObjectBase *settler)
{
    uint8_t *s = reinterpret_cast<uint8_t *>(settler);
    const int state8 = state;
    if (state8 == 13 || state8 == 16) {
        /* 0x45A58D: (word +8 + byte +0x24) modulo byte +7 */
        int sum = static_cast<int>(word8) + s[0x24];
        s[0x24] = static_cast<uint8_t>(sum % static_cast<int>(byte7 & 0xFF));
    } else if (state8 == 21) {
        /* 0x45A5AE: byte +0x24 minus the low byte of word +8 */
        s[0x24] = static_cast<uint8_t>(s[0x24] - (word8 & 0xFF));
    } else if (state8 == 22) {
        /* 0x45A5BD: byte +0x24 plus the low byte of word +8; reaching byte +7 sets it to 0 */
        uint8_t sum = static_cast<uint8_t>(s[0x24] + (word8 & 0xFF));
        s[0x24] = sum;
        if (sum >= static_cast<uint8_t>(byte7))
            s[0x24] = 0;
    }
}

/* 0x45A840 (thiscall, one argument: the settler; ret 4): slot 9, the release step on the settler's +0x5C cursor.
   A null record (+0x58) faults on its +4 read, as the original does. */
void CSlaveRole::ReleaseStep(game::simulation::ObjectBase *settler)
{
    auto deref = [](uint32_t address) -> uint32_t {
        return *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(address));
    };
    uint8_t *s = reinterpret_cast<uint8_t *>(settler);
    uint32_t *cursor = reinterpret_cast<uint32_t *>(s + 0x5C);
    *cursor = deref(*cursor);
    uint32_t record = *reinterpret_cast<uint32_t *>(s + 0x58);
    uint32_t next = deref(record + 4);
    if (*cursor == next)
        *cursor = (record != 0) ? deref(next) : 0;
    ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 10))(this, settler);
}

/* the states of the logic step (slot 10): the switch on the role's state (+0x04) and the values it writes */
#define SLAVE_STATE_WALK        7     /* 0x45A6C8 (and 33): the walk to the position moved by (short 0x0E, short 0x10) */
#define SLAVE_STATE_WALK_BACK   14    /* 0x45A702: the walk to the role's previous position (+0x1C) */
#define SLAVE_STATE_TASK_WAIT   16    /* 0x45A648: the task 0x1F, or the task 1 when the dword at +0x2C is negative */
#define SLAVE_STATE_TASK_IDLE   17    /* 0x45A635: byte +0x46 cleared, the task 0x1F */
#define SLAVE_STATE_RELEASE     24    /* 0x45A729: the target is released (ReleaseTarget) */
#define SLAVE_STATE_GOAL        28    /* 0x45A675: the settler's goal (GoalTable::SendIndexed with index 2) */
#define SLAVE_STATE_WALK_FLAGS  0x21  /* 33: the walk of state 7 with the flags 0x2000 */
#define SLAVE_WALK_FLAGS_ALT    0x2000
#define SLAVE_STATE_AFTER_WALK  6     /* the role's state after a walk */
#define SLAVE_ACTION_WALK       5     /* the settler's byte +0x46 after a walk */
#define SLAVE_TASK_WAIT         0x1F  /* the object task of a waiting settler (SetTaskByManager) */
#define SLAVE_TASK_IDLE         1
#define SLAVE_VT_RECORD_CLEAN   19    /* slot 19 of the record at a building target's +0x58: two arguments (target, settler id) */
#define SLAVE_TEXT_TASK_UNKNOWN ((const char *)0x0062BF18)  /* "SlaveRole - TakeJob unknown task" */
#define SLAVE_NEAR_DISTANCE     4     /* a flying entity at this hex distance or more is not taken */
#define SLAVE_FLAG_NOT_TAKEN    0x4000000  /* the flying entity's flag (+0x14) that keeps it */

/* 0x45A600 (thiscall, one argument: the settler; ret 4): slot 10, the logic step of the slave. The settler's cursor (the
   dword at +0x5C, plus 8) goes to SetCursor first. Then the role's state (+0x04) selects the step: 7 and 33 walk, 14 walks
   back, 16 and 17 set the settler's task, 24 releases the target (ReleaseTarget), 28 sends the goal. Other states, and the
   states outside 7..33, trace "SlaveRole - TakeJob unknown task". */
void CSlaveRole::LogicStep(game::simulation::ObjectBase *settler)
{
    uint8_t *s = reinterpret_cast<uint8_t *>(settler);
    uint32_t cursor = *reinterpret_cast<uint32_t *>(s + SETTLER_QUEUE_NODE);
    SetCursor(settler, reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(cursor + 8)));

    game::simulation::MovingEntity *walker = static_cast<game::simulation::MovingEntity *>(settler);
    const int stateValue = state;
    switch (stateValue) {
    case SLAVE_STATE_WALK:
    case SLAVE_STATE_WALK_FLAGS: {
        /* 0x45A6C8: the position moves by the role's (short 0x0E, short 0x10); pos is packed as (y << 16) | x */
        walker->byte24 = 1;
        uint32_t offset = static_cast<uint32_t>(static_cast<int32_t>(short10) + (pos >> 16)) << 16;
        offset += static_cast<uint32_t>(static_cast<int32_t>(short0E));
        pos = static_cast<int32_t>((static_cast<uint32_t>(pos) & 0xFFFF) + offset);
        int flags = (stateValue == SLAVE_STATE_WALK_FLAGS) ? SLAVE_WALK_FLAGS_ALT : 0;
        walker->WalkTo(pos, flags);
        FinishWalk(settler);
        break;
    }
    case SLAVE_STATE_WALK_BACK:
        /* 0x45A702: the walk to the previous position with no flags */
        walker->byte24 = 1;
        walker->WalkTo(prevPos, 0);
        FinishWalk(settler);
        break;
    case SLAVE_STATE_TASK_WAIT:
        /* 0x45A648 */
        if (Dword2C() >= 0) {
            walker->byte44 = 5;
            s[0x46] = 0xA;
            settler->SetTaskByManager(SLAVE_TASK_WAIT);
        } else {
            settler->SetTaskByManager(SLAVE_TASK_IDLE);
        }
        break;
    case SLAVE_STATE_TASK_IDLE:
        /* 0x45A635 */
        s[0x46] = 0;
        settler->SetTaskByManager(SLAVE_TASK_WAIT);
        break;
    case SLAVE_STATE_RELEASE:
        /* 0x45A729 */
        ReleaseTarget(settler);
        break;
    case SLAVE_STATE_GOAL:
        /* 0x45A675: the same code as 0x454040 (GoalTable::SendIndexed) with index 2: the word at +4 of the entry's pointer */
        game::roles::GoalTable::SendIndexed(settler, 2);
        break;
    default:
        ORIG_4F69B0(SLAVE_TEXT_TASK_UNKNOWN);
        break;
    }
}

/* 0x45A729 (thiscall, one argument: the settler; the state 24 part of slot 10). The role's word +0x20 names the target (0 =
   none, then the settler is released). Else the role's +0x18, +0x24 and +0x28 are cleared, the settler's byte +0x46 becomes
   0xA, and the settler leaves its task (CObjectManager::RemoveFromTask with the task dword at +0x30 and the settler id). The
   target's kind decides: a building (kind 8) gets slot 19 of the record at its +0x58 (target, settler id); a flying entity
   (kind 0x40) that is within the hex distance and not kept (flag 0x4000000 of +0x14) gets the original 0x470230 (SEH, not
   rebuilt yet); other kinds do nothing. A missing target, or a flying entity that is too far or kept, releases the settler. */
void CSlaveRole::ReleaseTarget(game::simulation::ObjectBase *settler)
{
    uint8_t *s = reinterpret_cast<uint8_t *>(settler);
    if (word20 == 0) {
        game::simulation::ReleaseObjectInCell(settler);
        return;
    }
    pos = 0;
    walkX = 0.0f; /* +0x24: the dword is cleared (0.0f has the same bits) */
    walkY = 0.0f; /* +0x28: the same */
    s[0x46] = 0xA;
    int32_t task = *reinterpret_cast<int32_t *>(s + 0x30); /* +0x30: the settler's task dword (not named in MovingEntity) */
    static_cast<game::simulation::CObjectManager *>(game::simulation::CObjectManager::Current())
        ->RemoveFromTask(task, settler->id);

    game::simulation::ObjectBase *target = g_objects[word20];
    if (target == nullptr) {
        game::simulation::ReleaseObjectInCell(settler);
        return;
    }
    if (target->kind == game::simulation::ObjectKind::Building) {
        /* the record at the target's +0x58 (not named) */
        void *record = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(target) + 0x58);
        ((void (CC_THISCALL *)(void *, void *, int))VFUNC(record, SLAVE_VT_RECORD_CLEAN))(record, target, settler->id);
        return;
    }
    if (target->kind == game::simulation::ObjectKind::FlyingEntity) {
        game::simulation::ObjectBase *flying = game::simulation::FlyingEntityOfId(word20);
        int32_t settlerPos = settler->pos;
        int dx = (flying->pos & 0xFFFF) - (settlerPos & 0xFFFF);
        int dy = (flying->pos >> 16) - (settlerPos >> 16);
        if (util::HexDistance(dx, dy) >= SLAVE_NEAR_DISTANCE || (flying->field14 & SLAVE_FLAG_NOT_TAKEN) != 0) {
            game::simulation::ReleaseObjectInCell(settler);
            return;
        }
        ORIG_470230(flying, settler->id);
    }
}

/* the end of a walk (states 7, 33 and 14): the role's state becomes 6, the settler's byte +0x46 becomes 5, and the role's
   slot 4 (the settler-role base step 0x458F20) runs on the settler */
void CSlaveRole::FinishWalk(game::simulation::ObjectBase *settler)
{
    state = SLAVE_STATE_AFTER_WALK;
    reinterpret_cast<uint8_t *>(settler)[0x46] = SLAVE_ACTION_WALK;
    ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 4))(this, settler);
}

} // namespace settlers
} // namespace roles
} // namespace game

/* hook entry: 0x45A840 (thiscall, one argument: the settler; ret 4) */
CC_THISCALL void S4R_CSlaveRole_ReleaseStep(game::roles::settlers::CSlaveRole *self, void *settler)
{
    self->ReleaseStep(static_cast<game::simulation::ObjectBase *>(settler));
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45A600 (thiscall, one argument: the settler; ret 4) */
CC_THISCALL void S4R_CSlaveRole_LogicStep(game::roles::settlers::CSlaveRole *self, void *settler)
{
    self->LogicStep(static_cast<game::simulation::ObjectBase *>(settler));
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45A570 (thiscall, one argument: the settler; ret 4) */
CC_THISCALL void S4R_CSlaveRole_CounterStep(game::roles::settlers::CSlaveRole *self, void *settler)
{
    self->CounterStep(static_cast<game::simulation::ObjectBase *>(settler));
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45A4A0 (thiscall, one argument: the target object; ret 4) */
CC_THISCALL void S4R_CSlaveRole_StateSwitch(game::roles::settlers::CSlaveRole *self, void *target)
{
    self->StateSwitch(static_cast<game::simulation::ObjectBase *>(target));
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45A2F0 (thiscall, one argument: the stream; ret 4); returns the role */
CC_THISCALL void *S4R_CSlaveRole_Load(game::roles::settlers::CSlaveRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

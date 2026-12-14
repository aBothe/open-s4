/**
 * @file CSlaveRole.cpp
 * @brief CSlaveRole (RTTI, vtable 0x5C9504), derived from ISettlerRole
 * @details
 *   `src/game/roles/settlers/CSlaveRole.cpp` (with `CSlaveRole.hpp`)
 *   Construct (0x45A270), Load (0x45A2F0: ISettlerRole::Load 0x458710 first, the vtable, the version (unsigned) must be 1 (else ThrowSettlerLoadError), then the ints +0x2C, +0x30, +0x34; hooked), ScalarDelete (0x45A2C0), TypeId (0x45A2B0), Kind (0x45A2A0), CleanWalk (0x45A420), CreateWalk (0x45A470), Reset (0x45A430), Slot15 (0x45B050), Release (0x45AFA0), IsFree (0x45AD90), Dump (0x45A390, slot 1: the base dump 0x458920 called as it is, then " 1 ", +0x2C, +0x30 and +0x34 as ints, each with spaces; hooked), StateSwitch (0x45A4A0, slot 7: the switch on the state +0x04, states 2, 6 and 16; calls ReleaseCellFlag (0x45B090) and slots 4, 9, 10 and 33; hooked), CounterStep (0x45A570, slot 8: the jump table of the states 13..22 on the settler's byte +0x24; hooked), ReleaseStep (0x45A840, slot 9: the +0x5C cursor of the settler, then slot 10; hooked), LogicStep (0x45A600, slot 10: SetCursor with the cursor +0x5C plus 8, then the state +0x04 selects: 7 and 33 walk (WalkTo with the role's pos moved by short +0x0E and +0x10, flags 0x2000 for 33), 14 walks back to the role's prevPos, then FinishWalk (state 6, byte +0x46 = 5, slot 4); 16 and 17 set the task; 24 is ReleaseTarget (word +0x20 0 releases, else the walk fields clear, CObjectManager::RemoveFromTask, a building's slot 19 record at +0x58, a flying entity within hex distance 3 and not kept goes to the original 0x470230, else the release (ReleaseObjectInCell)); 28 is GoalTable::SendIndexed with index 2; other states trace "TakeJob unknown task"; hooked). **Boundary:** 0x470230 (thiscall, one argument, ret 4: the flying entity's task for the settler id; SEH, not rebuilt yet) is called through its original address. EventSwitch (0x45A890, slot 14: the event switch on the event type: 1 object goal, 2 second object goal (no null check, kept), 3 goal with flags, 5 gather, 9 target dies (the release record into the list at 0x731DE8 when not busy, then the settler's goal or the goal finder), 25 call report, 28 flying entity; other types set the flag 0x80000000; hooked) and ReleaseCellFlag (0x45B090: clears the cell flag bit 0x20 and sets the role's +0x2C and +0x30 to -1; hooked) are rebuilt too. SpiralStep (0x45ADB0, slot 33: the spiral search for a building's site, the cursor +0x34, the site's callback and a random draw; hooked) and ReserveCell (0x45B060, the mirror of ReleaseCellFlag: sets +0x2C, +0x30 and the cell flag 0x20; hooked) are rebuilt too. Original: none left in this class; the flying entity case calls IFlyingEntity::AddPassenger (0x470230, `game/objects/IFlyingEntity.cpp`), which is rebuilt too. The random generator is now `CGameType::NextRandom` (CGameType +0x2C seed, +0x30 counter), also used by CLogic. Checked: checkrets 2184 hooks, 0 mismatches; a direct load of 5-load-settlers (10 s): 2184 of 2184 rebuilt functions installed, normal exit, no exception other than the 25 file probes, 0 `TakeJob unknown task` lines. SpiralStep and ReserveCell did not log in that save, so they are verified by the stack check and by reading only. The LogicStep branches (walk, task, release, goal) and the EventSwitch and ReleaseCellFlag branches did not log in that save (no `dies for` or `Freeing` line either), so they are verified by the stack check and by reading only. The Load, Dump and StateSwitch thunks did not log in that save either (a load does not dump, and the state switch writes no log line).
 */

/* CSlaveRole.cpp - CSlaveRole (CSlaveRole.hpp): 0x45A270 (Construct), 0x45A2C0 (ScalarDelete), 0x45A2B0 (TypeId),
   0x45A2A0 (Kind), 0x45A420 (CleanWalk, slot 3), 0x45A470 (CreateWalk, slot 5), 0x45A430 (Reset, slot 11),
   0x45B050 (Slot15), 0x45AFA0 (Release, slot 16), 0x45AD90 (IsFree, slot 19), 0x45A600 (LogicStep, slot 10).
   Rebuilt: slot 1 0x45A390 (the debug dump), slot 7 0x45A4A0 (the state switch), slot 8 0x45A570 (the counter step),
   slot 9 0x45A840 (the release step on the +0x5C cursor), slot 10 0x45A600 (the logic step, a jump table; its state 24
   part is ReleaseTarget, and the flying entity case calls the original 0x470230, a boundary).
   Rebuilt also: slot 14 0x45A890 (the event switch, EventSwitch) and its helper 0x45B090 (ReleaseCellFlag).
   Rebuilt also: slot 33 0x45ADB0 (SpiralStep, the spiral search for a building's site) and its helper 0x45B060 (ReserveCell).
   The flying entity case of ReleaseTarget calls IFlyingEntity::AddPassenger (0x470230, game/objects/IFlyingEntity.cpp).
   The base constructor 0x4586C0 and the base destructor 0x45A2E0 (ISettlerRole) are called as they are. */
#include "game/Landscape.hpp"
#include "s4.h"
#include "msvc6_stream.h"
#include "game/roles/settlers/CSlaveRole.hpp"
#include "game/roles/settlers/SettlerConstants.hpp"
#include "game/ObjectIds.hpp"
#include "game/CObjectList.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/CObjectManager.hpp"
#include "game/roles/GoalTable.hpp"
#include "util/HexDistance.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/CGameType.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/CLogic.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/roles/CCallReport.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/roles/MovingOf.hpp"

using game::simulation::CObjectList;

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_45A2E0  ((void (CC_THISCALL *)(void *))0x0045A2E0)   /* ret 0: the ISettlerRole destructor body (vtable 0x5C67A8) */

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
    walk->SetPosition(-1, 0); /* slot 2 (0x523A20), the same function in all five walker vtables: a direct call */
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
    ReleaseCellFlag();
    if (word20 != 0) {
        S4R_Trace(SLAVE_TEXT_FREEING, (int)settler->id, (int)word20);
        game::simulation::ObjectBase *target = CObjectList::Instance()[word20];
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
        ReleaseCellFlag();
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
    const int state8 = state;
    if (state8 == 13 || state8 == 16) {
        /* 0x45A58D: (word +8 + byte +0x24) modulo byte +7 */
        int sum = static_cast<int>(word8) + MovingOf(settler).byte24;
        MovingOf(settler).byte24 = static_cast<uint8_t>(sum % static_cast<int>(byte7 & 0xFF));
    } else if (state8 == 21) {
        /* 0x45A5AE: byte +0x24 minus the low byte of word +8 */
        MovingOf(settler).byte24 = static_cast<uint8_t>(MovingOf(settler).byte24 - (word8 & 0xFF));
    } else if (state8 == 22) {
        /* 0x45A5BD: byte +0x24 plus the low byte of word +8; reaching byte +7 sets it to 0 */
        uint8_t sum = static_cast<uint8_t>(MovingOf(settler).byte24 + (word8 & 0xFF));
        MovingOf(settler).byte24 = sum;
        if (sum >= static_cast<uint8_t>(byte7))
            MovingOf(settler).byte24 = 0;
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
        const game::MapPosition at(targetPos);
        targetPos = game::MapPosition::Pack(at.FineX() + short0E, at.FineY() + short10);
        int flags = (stateValue == SLAVE_STATE_WALK_FLAGS) ? SLAVE_WALK_FLAGS_ALT : 0;
        walker->WalkTo(targetPos, flags);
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
            walker->heading = game::Heading::MinusY;
            MovingOf(settler).byte46 = 0xA;
            settler->SetTaskByManager(SLAVE_TASK_WAIT);
        } else {
            settler->SetTaskByManager(SLAVE_TASK_IDLE);
        }
        break;
    case SLAVE_STATE_TASK_IDLE:
        /* 0x45A635 */
        MovingOf(settler).byte46 = 0;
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
        S4R_Trace(SLAVE_TEXT_TASK_UNKNOWN);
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
    if (word20 == 0) {
        game::simulation::ReleaseObjectInCell(settler);
        return;
    }
    targetPos = 0;
    walkX = 0.0f; /* +0x24: the dword is cleared (0.0f has the same bits) */
    walkY = 0.0f; /* +0x28: the same */
    MovingOf(settler).byte46 = 0xA;
    int32_t task = MovingOf(settler).dword30; /* +0x30: the settler's task dword (not named in MovingEntity) */
    static_cast<game::simulation::CObjectManager *>(game::simulation::CObjectManager::Current())
        ->RemoveFromTask(task, settler->id);

    game::simulation::ObjectBase *target = CObjectList::Instance()[word20];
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
        reinterpret_cast<game::simulation::IFlyingEntity *>(flying)->AddPassenger(settler->id);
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

/* ---- slot 14 (0x45A890, the event switch) and the cell flag helper 0x45B090 ---- */

/* the globals of the event switch (addresses from the disassembly; the names are guesses, see the comments) */
#define GOAL_FINDER_PTR        0x0064F0C0  /* the goal finder (a pointer; no RTTI class): slot 6 gives the object of a kind, slot 2 a goal */
#define RELEASE_LIST_HEAD      0x00731DE8  /* the head sentinel of the release list; the release record is inserted before it (guess) */
#define RELEASE_LIST_TAIL      0x00731DEC  /* the list's last node, passed to the insert (guess) */
#define RELEASE_LIST_BUSY      0x00731DF0  /* the busy flag of the release list: a record is added only while it is 0 (guess) */
#define CELL_FLAG_BASE_PTR     0x00681CF0  /* a pointer to the cell flag bytes (0x45B090 reads it as a pointer) */
#define CELL_RECORD_TABLE      0x00681DFC  /* uint16 per cell: the record index (DEP_CELL_REC) */
#define OBJECT_RECORD_TABLE    0x009040FC  /* dwords, 5 per record, compared by their low word (OBJECT_RECORDS) */
#define RELEASE_MANAGER        0x0062C8DC  /* the object release manager (OBJECT_RELEASE_MANAGER): slot 7 takes an object id */
#define ENTITY_TASK_VTABLE     0x005C3018  /* the vtable stored at +0x00 of the release record (EntityTask) */
#define RELEASE_RECORD_SIZE    0x18        /* the release record: 0x18 bytes */
#define SLAVE_TEXT_DIES        "SlaveRole: Target %i dies for %i"  /* the trace text of event type 9 (the same text as the game's) */

#define SLAVE_STATE_CALLED     0x11        /* the role's state of a called settler: type 5 needs it, type 25 sets it */
#define SLAVE_FLAG_WALK_STOP   0x8000      /* the settler's flag cleared by type 25 (the flags 0x2100 are set then) */
#define SLAVE_FLAGS_CALL       0x2100      /* the settler's flags set by type 25 */
#define SLAVE_FLAGS_REACHED    0x2200      /* the settler's flags 0x2000 and 0x200 cleared by type 28 */
#define SLAVE_FLAG_UNHANDLED   0x80000000  /* the settler's flag the default case of the event switch sets */
#define CELL_FLAG_CLEAR_20     0xDF        /* the cell flag bit 0x20 that 0x45B090 clears */
#define SPIRAL_STEPS           0x23        /* slot 33 tries 0x23 spiral cells per call (the cursor +0x34 moves by one per cell) */
#define SPIRAL_DX_DY_TABLE     0x0066E6EC  /* signed bytes dx, dy at stride 4: the spiral offsets from the centre (guess) */
#define SPIRAL_RING_COUNT_TABLE 0x0066E5BE /* uint16 at stride 4, indexed by the site's radius: the spiral's step count (guess) */
#define SPIRAL_SITE_TABLE      0x0072E154  /* 44-byte entries, each a pointer to a record whose first dword is the callback;
                                               the entry is 44 * (site offset + 70 * the building's kind nibble) (guess) */
#define BUILDING_TYPE_SPIRAL   0x31        /* the building's word +0x0C that slot 33 needs (the type is not named yet) */
#define BUILDING_SITE_PTR      0x178       /* the building role's pointer to its site record (past the end of IBuildingRole; guess) */
#define SITE_OFFSET_INDEX      0x1DE       /* the site's signed byte: the offset index of the spiral table (guess) */
#define SITE_OFFSET_RADIUS     0x1EC       /* the site's dword: the radius of the spiral */
#define RANDOM_ACCEPT_HIGH     0x20000000  /* a random draw is accepted when the high word of the new seed reaches this */

/* the cell index of a packed position (y << 16 | x): y * the map width + x; the width is the global at 0x6829A8 */
static int CellOfPos(int32_t pos)
{
    return (pos >> 16) * game::Landscape::Get().Size() + (pos & 0xFFFF);
}

/* true when the object and the settler have the same cell record (the low words of their two object records match).
   The object's position is the dword at its +0x4C (not named in ObjectBase). */
static bool SameCellRecord(game::simulation::ObjectBase *settler, game::simulation::ObjectBase *obj)
{
    int32_t objPos = *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(obj) + 0x4C);
    uint16_t recA = reinterpret_cast<uint16_t *>(CELL_RECORD_TABLE)[CellOfPos(objPos)];
    uint16_t recB = reinterpret_cast<uint16_t *>(CELL_RECORD_TABLE)[CellOfPos(settler->pos)];
    uint32_t a = reinterpret_cast<uint32_t *>(OBJECT_RECORD_TABLE)[5 * recA];
    uint32_t b = reinterpret_cast<uint32_t *>(OBJECT_RECORD_TABLE)[5 * recB];
    return ((a ^ b) & 0xFFFF) == 0;
}

/* the goal finder's answer for the settler's kind (byte +0x20 >> 4). A missing object returns. An object in the settler's
   cell record gives the settler's goal to the finder (slot 2) when notifyOnMatch is set; else nothing happens. Any other
   object releases the settler (ReleaseObjectInCell). */
static void FinderFallback(game::simulation::ObjectBase *settler, bool notifyOnMatch)
{
    void *finder = *reinterpret_cast<void **>(GOAL_FINDER_PTR);
    int kind = static_cast<uint8_t>(settler->byte20) >> 4;
    game::simulation::ObjectBase *obj =
        ((game::simulation::ObjectBase *(CC_THISCALL *)(void *, int))VFUNC(finder, 6))(finder, kind);
    if (obj == nullptr)
        return;
    if (SameCellRecord(settler, obj)) {
        if (notifyOnMatch)
            ((void (CC_THISCALL *)(void *, int))VFUNC(finder, 2))(finder, settler->id);
        return;
    }
    game::simulation::ReleaseObjectInCell(settler);
}

/* the release record of event type 9 (0x18 bytes, an EntityTask copy), inserted into the release list by 0x447470 (the list
   insert of the loaders, ecx = the head) when the list is not busy. The original writes only the bytes below; the other bytes
   are zero here (the two bytes at +0x16 are not written by the original, so their value there is stack garbage). */
static void AddReleaseRecord()
{
    if (*reinterpret_cast<int32_t *>(RELEASE_LIST_BUSY) != 0)
        return;
    uint8_t record[RELEASE_RECORD_SIZE] = {};
    *reinterpret_cast<uint32_t *>(record + 0x00) = ENTITY_TASK_VTABLE;
    record[0x04] = 0x1B;
    record[0x06] = 0xFF;
    record[0x07] = 0xFF;
    record[0x08] = 1;
    *reinterpret_cast<uint16_t *>(record + 0x0E) = 0x145;
    record[0x14] = 1;
    record[0x15] = 1;
    void *head = reinterpret_cast<void *>(RELEASE_LIST_HEAD);
    void *tail = *reinterpret_cast<void **>(RELEASE_LIST_TAIL);
    /* 0x447470: thiscall (ecx = the head), three stack arguments, ret 0xC: the output (the new node's iterator, always
       written: `mov [arg1], esi` at its end), the position node (arg2) and the entry (arg3). The output must be a real
       slot; a null one is written through and crashes. */
    void *newNode = nullptr;
    ((void (CC_THISCALL *)(void *, void **, void *, const void *))0x00447470)(head, &newNode, tail, record);
}

/* 0x45B090 (thiscall, no arguments; ret 0): when the role's x (+0x2C, the dword Dword2C) is not negative, the cell flag bit 0x20
   of the cell at base + width * y + x is cleared (y is field30, the base the pointer at 0x681CF0, the width the global at
   0x6829A8). Then both dwords become -1. Called by Release, StateSwitch (state 16) and the event switch (type 1). */
void CSlaveRole::ReleaseCellFlag()
{
    int32_t x = Dword2C();
    if (x < 0)
        return;
    int32_t y = field30;
    uint8_t *cells = *reinterpret_cast<uint8_t **>(CELL_FLAG_BASE_PTR);
    uint8_t *cell = cells + game::Landscape::Get().Size() * y + x;
    *cell &= CELL_FLAG_CLEAR_20;
    Dword2C() = -1;
    field30 = -1;
}

/* 0x45B060 (thiscall, two arguments: x, y; ret 8): the mirror of ReleaseCellFlag. The dword +0x2C becomes x, +0x30 becomes y,
   and the cell flag bit 0x20 of the cell base + width * y + x is set. */
void CSlaveRole::ReserveCell(int x, int y)
{
    Dword2C() = x;
    field30 = y;
    uint8_t *cells = *reinterpret_cast<uint8_t **>(CELL_FLAG_BASE_PTR);
    cells[game::Landscape::Get().Size() * y + x] |= 0x20;
}

/* 0x45ADB0 (slot 33, thiscall, one argument: the centre object, whose position is where the spiral starts; ret 4; returns bool).
   The target (the role's word +0x20) must be a building of type BUILDING_TYPE_SPIRAL, else false (no draw). The building's site
   record (the pointer at the building role's +0x178) gives the spiral: the offset index (a signed byte at +0x1DE, with the
   building's kind nibble, selects the callback record) and the radius (the dword at +0x1EC; the ring count table gives the
   step limit). From the cursor (+0x34), up to 0x23 cells are tried: the cell (x, y) is the centre plus the spiral offset,
   and the cell (x, y + 1) is the one reserved. A candidate is taken when x, y and y + 1 are on the map, the hex distance of
   (x, y) from the building's position (+0x50) is at most the radius, the flag 0x20 of the cell (x, y + 1) is clear, the
   callback (cdecl (x, y, 0)) is nonzero, and a random draw has a high word of at least 0x20000000. The cell is reserved
   (ReserveCell (x, y + 1)) and the centre becomes the role's position target (SetTargetPos). The cursor stays at the found
   index. When the 0x23 cells are used up it returns false without a reset; when the ring count is passed it resets the
   cursor to 0 and returns false. ReleaseCellFlag runs first. */
bool CSlaveRole::SpiralStep(game::simulation::ObjectBase *center)
{
    ReleaseCellFlag();
    uint16_t targetId = word20;
    if (targetId == 0)
        return false;
    game::simulation::ObjectBase *building = CObjectList::Instance()[targetId];
    if (building == nullptr || building->kind != game::simulation::ObjectKind::Building || building->word0C != BUILDING_TYPE_SPIRAL)
        return false;
    game::simulation::CBuilding *bld = static_cast<game::simulation::CBuilding *>(building);
    int32_t buildingPos = bld->point50;
    int bX = buildingPos & 0xFFFF;
    int bY = buildingPos >> 16;
    uint8_t *site = *reinterpret_cast<uint8_t **>(reinterpret_cast<uint8_t *>(bld->role) + BUILDING_SITE_PTR);
    int kind = building->byte20 & 0xF;
    int offsetIndex = static_cast<int8_t>(site[SITE_OFFSET_INDEX]);
    int radius = *reinterpret_cast<int32_t *>(site + SITE_OFFSET_RADIUS);
    uint32_t siteRecord = *reinterpret_cast<uint32_t *>(SPIRAL_SITE_TABLE + 44 * (offsetIndex + 70 * kind));
    uint32_t callbackAddr = *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(siteRecord));
    auto callback = reinterpret_cast<int(CC_CDECL *)(int, int, int)>(static_cast<uintptr_t>(callbackAddr));
    int limit = *reinterpret_cast<uint16_t *>(SPIRAL_RING_COUNT_TABLE + 4 * radius);
    int32_t startCursor = field34;
    int32_t end = static_cast<int32_t>(static_cast<uint32_t>(startCursor) + SPIRAL_STEPS);
    if (startCursor >= end)
        return false; /* kept from 0x45ADB0: only true when the cursor wraps */
    int centreX = center->pos.FineX();
    int centreY = center->pos.FineY();
    int32_t cursor = startCursor;
    for (;;) {
        ++cursor;
        field34 = cursor;
        if (cursor > limit) {
            field34 = 0;
            return false;
        }
        int dx = reinterpret_cast<const int8_t *>(SPIRAL_DX_DY_TABLE)[4 * cursor];
        int dy = reinterpret_cast<const int8_t *>(SPIRAL_DX_DY_TABLE)[4 * cursor + 1];
        int x = centreX + dx;
        int y = centreY + dy;
        uint32_t w = static_cast<uint32_t>(game::Landscape::Get().Size());
        bool ok = static_cast<uint32_t>(x) < w && static_cast<uint32_t>(y) < w && static_cast<uint32_t>(y + 1) < w;
        if (ok)
            ok = util::HexDistance(x - bX, y - bY) <= radius;
        if (ok) {
            uint8_t *cells = *reinterpret_cast<uint8_t **>(CELL_FLAG_BASE_PTR);
            ok = (cells[static_cast<int>(w) * (y + 1) + x] & 0x20) == 0;
        }
        if (ok)
            ok = callback(x, y, 0) != 0;
        if (ok) {
            uint32_t seed = game::CGameType::Current()->NextRandom();
            ok = (seed & 0xFFFF0000u) >= RANDOM_ACCEPT_HIGH;
            if (ok) {
                if (x == -1)
                    return false;
                ReserveCell(x, y + 1);
                SetTargetPos(center, x, y + 1);
                return true;
            }
        }
        if (field34 >= end)
            return false;
    }
}

/* 0x45A890 (thiscall, two arguments: the settler, the event; ret 8): slot 14, the event switch of the role. The event's type
   (+0x04) selects the case: 1 (0x45AA12) an object goal, 2 (0x45AA7D) a second object goal, 3 (0x45AACB) a goal with the event's
   flags as the target, 5 (0x45AB44) the gather, 9 (0x45A8B9) the target dies, 25 (0x45ACCC) the call report, 28 (0x45AB91) a
   flying entity. Any other type sets the settler's flag 0x80000000 (0x45AD30). */
void CSlaveRole::EventSwitch(game::simulation::ObjectBase *settler, game::roles::RoleEvent *event)
{
    uint8_t *s = reinterpret_cast<uint8_t *>(settler);
    switch (event->type) {
    case 1: /* 0x45AA12: an object goal; a building target gives the settler its goal 1 */
        ReleaseCellFlag();
        if (word20 != 0) {
            game::simulation::ObjectBase *target = CObjectList::Instance()[word20];
            if (target == nullptr || target->kind != game::simulation::ObjectKind::Building)
                break;
            SetTarget(settler, static_cast<int>(*reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(target) + 0x50)));
            game::roles::GoalTable::SendIndexed(settler, 1);
        } else {
            ReleaseVirtual(settler, -1);
        }
        break;

    case 2: /* 0x45AA7D: a second object goal. Bug of the original kept: the object is used without a null or a kind check. */
        if (word20 != 0) {
            game::simulation::ObjectBase *target = CObjectList::Instance()[word20];
            SetTarget(settler, static_cast<int>(*reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(target) + 0x48)));
            game::roles::GoalTable::SendIndexed(settler, 0);
        } else {
            ReleaseVirtual(settler, -1);
        }
        break;

    case 3: /* 0x45AACB: the event's flags are the target, its entity the task; then the goal of the entry */
        SetTarget(settler, static_cast<int>(event->flags));
        SetTask(static_cast<int>(event->entity));
        {
            unsigned kind = settler->byte20 & 0xF;
            uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->word0C);
            game::roles::GoalTable::Send(settler, kind, game::roles::GoalTable::Word(entry, 2));
        }
        break;

    case 5: /* 0x45AB44: the gather. A called settler (state 0x11) that slot 33 accepts takes its cursor and runs slot 10. */
        if (state == SLAVE_STATE_CALLED &&
            ((uint8_t (CC_THISCALL *)(void *, void *))VFUNC(this, 33))(this, settler) != 0) {
            void *record = *reinterpret_cast<void **>(s + 0x58);
            if (record != nullptr) {
                void *inner = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(record) + 4);
                *reinterpret_cast<uint32_t *>(s + 0x5C) = *reinterpret_cast<uint32_t *>(inner);
            } else {
                *reinterpret_cast<uint32_t *>(s + 0x5C) = 0;
            }
            ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 10))(this, settler);
        }
        settler->SetTaskByManager(SLAVE_TASK_IDLE);
        break;

    case 9: /* 0x45A8B9: the target dies. The release record goes to the list; with an entity the settler is sent on, else the
               goal finder decides. */
        S4R_Trace(SLAVE_TEXT_DIES, static_cast<int>(event->objectId), static_cast<int>(settler->id));
        ReleaseVirtual(settler, -1);
        AddReleaseRecord();
        if (static_cast<int32_t>(event->entity) > 0) {
            ((void (CC_THISCALL *)(void *, void *, int))VFUNC(settler, 28))(settler, reinterpret_cast<void *>(RELEASE_LIST_HEAD), -1);
            MovingOf(settler).byte46 = 0xA;
            game::simulation::CLogic *logic = game::simulation::CLogic::Current();
            void *callee = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(logic) + 0x20);
            ((void (CC_THISCALL *)(void *, int, int, int, int, int))VFUNC(callee, 3))(
                callee, 9, 4, static_cast<int>(settler->id), static_cast<int>(event->entity), 0);
        } else {
            FinderFallback(settler, true);
        }
        break;

    case 25: /* 0x45ACCC: the call report: the cell search of the report (x low word, y high word of the entity) */
    {
        uint32_t count = event->entity;
        game::roles::CCallReport::Instance()->Report(settler->id, static_cast<int>(count & 0xFFFF), static_cast<int>(count >> 16));
        reinterpret_cast<game::movement::CWalking *>(settler)->Reregister();
        settler->field14 = (settler->field14 & ~SLAVE_FLAG_WALK_STOP) | SLAVE_FLAGS_CALL;
        ReleaseVirtual(settler, -1);
        state = SLAVE_STATE_CALLED;
        void *finder = *reinterpret_cast<void **>(GOAL_FINDER_PTR);
        ((void (CC_THISCALL *)(void *, int))VFUNC(finder, 2))(finder, settler->id);
    }
        break;

    case 28: /* 0x45AB91: a flying entity. A flying entity that is not kept gives the settler its position and goal. */
    {
        unsigned kind = settler->byte20 & 0xF;
        uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->word0C);
        game::simulation::ObjectBase *flying = game::simulation::FlyingEntityOfId(static_cast<int>(event->objectId));
        if (flying != nullptr && (flying->field14 & SLAVE_FLAG_NOT_TAKEN) == 0) {
            int32_t p = flying->pos;
            if (p == 0)
                break;
            SetTargetPos(settler, p & 0xFFFF, p >> 16);
            game::roles::GoalTable::Send(settler, kind, game::roles::GoalTable::Word(entry, 0));
            settler->field14 &= ~SLAVE_FLAGS_REACHED;
            void *manager = *reinterpret_cast<void **>(RELEASE_MANAGER);
            ((void (CC_THISCALL *)(void *, int))VFUNC(manager, 7))(manager, settler->id);
        } else {
            FinderFallback(settler, false);
        }
    }
        break;

    default: /* 0x45AD30: any other type */
        settler->field14 = static_cast<int>(static_cast<uint32_t>(settler->field14) | SLAVE_FLAG_UNHANDLED);
        break;
    }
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

/* hook entry: 0x45A890 (thiscall, two arguments: the settler, the event; ret 8) */
CC_THISCALL void S4R_CSlaveRole_EventSwitch(game::roles::settlers::CSlaveRole *self, void *settler, void *event)
{
    self->EventSwitch(static_cast<game::simulation::ObjectBase *>(settler), static_cast<game::roles::RoleEvent *>(event));
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45B090 (thiscall, no arguments; ret 0) */
CC_THISCALL void S4R_CSlaveRole_ReleaseCellFlag(game::roles::settlers::CSlaveRole *self)
{
    self->ReleaseCellFlag();
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45ADB0 (thiscall, one argument: the centre object; ret 4) */
CC_THISCALL bool S4R_CSlaveRole_SpiralStep(game::roles::settlers::CSlaveRole *self, void *center)
{
    auto result = self->SpiralStep(static_cast<game::simulation::ObjectBase *>(center));
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45B060 (thiscall, two arguments: x, y; ret 8) */
CC_THISCALL void S4R_CSlaveRole_ReserveCell(game::roles::settlers::CSlaveRole *self, int x, int y)
{
    self->ReserveCell(x, y);
    S4R_NO_TAIL_JUMP();
}

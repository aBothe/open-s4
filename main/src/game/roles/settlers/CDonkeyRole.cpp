/**
 * @file CDonkeyRole.cpp
 * @brief CDonkeyRole (RTTI)
 * @details
 *   `src/game/roles/settlers/CDonkeyRole.cpp` (class CDonkeyRole, vtable 0x5C6D18, role id 0x14 = DONKEY)
 *   the donkey role, partly rebuilt. Rebuilt and hooked: Construct (0x448050, the factory's type 0x14: the base constructor, the vtable, the fields zeroed; the bytes past the struct written as raw offsets), GlobalValue (0x4480D0, slot 0), RoleId (0x4480B0, slot 18), IsIdle (0x4480C0), and 0x448580, 0x448670, 0x448820, 0x448590, and the target setter 0x449050 (SetTargetPos, not in a vtable; the catapult mixin's slot 4 calls it for role id 0x14). Original: the dump (0x4482F0, slot 1), the deleting destructor (0x4480E0, slot 2), the load constructor (0x448110), the step after a release (0x448A90, slot 9), the logic step (0x448850, slot 10), the job step (0x4486A0, slot 7), the handler (0x449490, slot 14), the check of slot 17 (0x4485E0), slot 33 (0x4493D0). Checked: checkrets 2127 hooks, 0 mismatches; seed traces identical with the constructor hook on and off for romans1, vikings1, mayans1 (6/6 each, fast start).
 */

/* CDonkeyRole.cpp - CDonkeyRole (CDonkeyRole.hpp), partial: 0x448050, 0x4480D0, 0x4480B0, 0x4480C0, 0x448580, 0x448670, 0x448820,
   0x448590, 0x449050, 0x448A90 (QueueStep, slot 9) and 0x4485E0 (CheckTarget, slot 17). Not rebuilt yet: the dump (0x4482F0, slot 1),
   the load constructor (0x448110), the logic step (0x448850, slot 10), the job step (0x4486A0, slot 7), the handler (0x449490,
   slot 14), slot 33 (0x4493D0), and the helper 0x449370 that QueueStep calls.
   Rebuilt, not hooked yet: the field getters 0x448DD0 (ReturnField34) and 0x448EB0 (ReturnField38). */
#include "game/roles/SettlerRoleId.hpp"
#include "s4.h"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/GoalTable.hpp"

using game::simulation::ObjectFlags;

/* the goal word of the donkey's check (slot 17) */
#define DONKEY_GOAL_WORD      0xA2

/* 0x449370 (thiscall, no arguments; ret 0; not rebuilt): the donkey's helper that slot 9 runs when the task list has ended. It works on
   this role and its target (targetId); called by its address, its al result is not used by slot 9. */
#define DONKEY_TASK_END_CHECK 0x00449370

/* the role id of the donkey (the value of slot 18) */

/* the state of a donkey that walks (the state byte at +0x04 that WalkAdvance tests) */
#define DONKEY_STATE_WALK     0x20

/* the global of slot 0 (the owner is not known) */
#define DONKEY_GLOBAL_VALUE   GAME_VAR(int, 0x0062965C)

/* operator delete (cdecl, one argument: the block) */
#define OPERATOR_DELETE(block) ((void (CC_CDECL *)(void *))0x005AFEF6)((block))

/* the ISettlerRole vtable that the base destructor body stores (0x448100 in the original) */
#define DONKEY_BASE_VTABLE 0x005C67A8

/* original functions still called */

namespace game {
namespace roles {
namespace settlers {

/* 0x448050 (thiscall, no arguments; ret 0; returns this) */
CDonkeyRole *CDonkeyRole::Construct()
{
    game::roles::ISettlerRole::Construct();
    *(void **)this = (void *)0x005C6D18;
    field3C = 0;
    field44 = 0;
    entries[1].byte08 = 0;
    field6C = 0;
    field70 = 0;
    field74 = 0;
    byte78 = 0;
    byte2C = 0;
    field50 = 0;
    entries[0].first = 0;
    entries[0].field08 = 0;
    entries[1].first = 0;
    field38 = 0;
    field34 = 0;
    word4C = 0;
    word4A = 0;
    field40 = 0;
    byte2E = 0;
    byte2F = 0;
    return this;
}

/* 0x4480D0 (thiscall, no arguments; ret 0) */
int CDonkeyRole::GlobalValue()
{
    return DONKEY_GLOBAL_VALUE;
}

/* 0x4480B0 (thiscall, no arguments; ret 0) */
int CDonkeyRole::RoleId()
{
    return static_cast<int>(game::roles::SettlerRoleId::DONKEY);
}

/* 0x4480C0 (thiscall, no arguments; ret 0) */
int CDonkeyRole::IsIdle()
{
    return field40 == 0 ? 1 : 0;
}

/* 0x448580 (thiscall, one argument: the settler; ret 4) */
void CDonkeyRole::Unlink(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
}

/* 0x448670 (thiscall, one argument: the settler; ret 4). The this pointer is not read (the original overwrites ecx with the
   argument before the first use). */
void *CDonkeyRole::MakeWalker(game::simulation::ObjectBase *settler)
{
    unsigned player = settler->byte20 >> 4;
    void *walker = S4R_CWalking_Create(0, (int)player);
    static_cast<game::movement::CWalking *>(walker)->SetPosition(-1, 0); /* slot 2 (0x523A20), a direct call */
    return walker;
}

/* 0x448820 (thiscall, one argument: the settler; ret 4). Only in the walk state (0x20); the settler's byte at +0x24 is a
   field of the settler's own object (beyond ObjectBase's 0x24 bytes), so it is addressed as a byte. */
void CDonkeyRole::WalkAdvance(game::simulation::ObjectBase *settler)
{
    if (state != DONKEY_STATE_WALK)
        return;
    uint8_t &walkByte = MovingOf(settler).frame;
    walkByte = (uint8_t)(walkByte + (uint8_t)word8);
    if (walkByte >= (uint8_t)frames)
        walkByte = 0;
}

/* 0x448590 (thiscall, one argument: the settler; ret 4). The settler's flags keep the bits of 0xFFFCDDFF and get 0x4000. */
void CDonkeyRole::Assign(game::simulation::ObjectBase *settler)
{
    targetId = settler->id;
    settler->Reregister();
    settler->RemoveFlag(ObjectFlags::Selected | ObjectFlags::Selectable | ObjectFlags::Bit16 | ObjectFlags::Bit17);
    settler->AddFlag(ObjectFlags::SelectableAux);
    field34 = 0;
    field38 = 0;
    field40 = 0;
}

/* 0x449050 (thiscall, one argument: a position; ret 4). Does nothing while the word at +0x4C is zero. The target is the
   object of targetId when it is of kind 1, else none; the position is stored at +0x18; while the byte at +0x2F is set the
   target walks to the position (MovingEntity::WalkTo, flags 0) and runs BaseStepBody on it. A target of none with the
   byte set is a null walk, as in the original. */
void CDonkeyRole::SetTargetPos(uint32_t pos)
{
    if (word4C == 0) {
        return;
    }
    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
    if (target != nullptr && target->kind != game::simulation::ObjectKind::Settler) {
        target = nullptr;
    }
    targetPos = game::map::MapPosition(static_cast<int>(pos));
    if (byte2F != 0) {
        reinterpret_cast<game::simulation::MovingEntity *>(target)->WalkTo(static_cast<int>(pos), 0);
        BaseStepBody(target);
    }
}

/* 0x448D00 (thiscall, no arguments; ret 0; returns a bool): true when the first dword of one of the two 12-byte entries of
   the table at +0x54 is not zero. */
bool CDonkeyRole::HasTableEntry()
{
    for (int i = 0; i < 2; ++i) {
        if (entries[i].first != 0) {
            return true;
        }
    }
    return false;
}

/* 0x448DD0 (thiscall, no arguments; ret 0): returns the dword at +0x34 (field34) */
int CDonkeyRole::ReturnField34()
{
    return field34;
}

/* 0x448EB0 (thiscall, no arguments; ret 0): returns the dword at +0x38 (field38) */
int CDonkeyRole::ReturnField38()
{
    return field38;
}

/* 0x448A90 (thiscall, one argument: the settler; ret 4; virtual slot 9). Same walk of the task list as the carrier's QueueStep. */
void CDonkeyRole::QueueStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    mover.task = mover.task->next;
    if (mover.task != mover.taskList->sentinel) {
        LogicStep(settler);
    } else {
        ((void (CC_THISCALL *)(void *))DONKEY_TASK_END_CHECK)(this);
    }
}

/* 0x4485E0 (thiscall, one argument, not read; ret 4; virtual slot 17). Every exit returns 0. The original reads the target's kind
   nibble and calls the target's slot 28 through GoalTable::Send; when the target is not a settler the original still reads its byte
   +0x20 at address 0x20 (a crash), and this port does the same. */
int32_t CDonkeyRole::CheckTarget(int32_t)
{
    if (!HasTableEntry()) {
        return 0;
    }
    if (targetId == 0) {
        return 0;
    }
    if (state == DONKEY_STATE_WALK) {
        return 0;
    }
    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
    if (target != nullptr && target->kind != game::simulation::ObjectKind::Settler) {
        target = nullptr;
    }
    /* bug of the original kept: a null target is read at +0x20 (see above) */
    game::roles::GoalTable::Send(target, target->byte20 & 0xF, DONKEY_GOAL_WORD);
    return 0;
}

/* 0x4480E0 (thiscall, one argument: the flags; ret 4; returns this): the deleting destructor. The base destructor body
   (0x448100 in the original) stores the ISettlerRole vtable; then bit 0 of the flags frees the block. */
CDonkeyRole *CDonkeyRole::DeletingDestructor(uint32_t flags)
{
    *(void **)this = (void *)DONKEY_BASE_VTABLE;
    if ((flags & 1u) != 0) {
        OPERATOR_DELETE(this);
    }
    return this;
}

}
}
}

CC_THISCALL game::roles::settlers::CDonkeyRole *S4R_CDonkeyRole_Construct(game::roles::settlers::CDonkeyRole *self)
{
    return self->Construct();
}

CC_THISCALL int S4R_CDonkeyRole_GlobalValue(game::roles::settlers::CDonkeyRole *self)
{
    return self->GlobalValue();
}

CC_THISCALL int S4R_CDonkeyRole_RoleId(game::roles::settlers::CDonkeyRole *self)
{
    return self->RoleId();
}

CC_THISCALL int S4R_CDonkeyRole_IsIdle(game::roles::settlers::CDonkeyRole *self)
{
    return self->IsIdle();
}

CC_THISCALL void S4R_CDonkeyRole_Unlink(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    self->Unlink(settler);
}

CC_THISCALL void *S4R_CDonkeyRole_MakeWalker(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    return self->MakeWalker(settler);
}

CC_THISCALL void S4R_CDonkeyRole_WalkAdvance(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    self->WalkAdvance(settler);
}

CC_THISCALL void S4R_CDonkeyRole_Assign(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    self->Assign(settler);
}

CC_THISCALL void S4R_CDonkeyRole_SetTargetPos(game::roles::settlers::CDonkeyRole *self, uint32_t pos)
{
    self->SetTargetPos(pos);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

game::roles::settlers::CDonkeyRole *CC_THISCALL S4R_CDonkeyRole_DeletingDestructor(game::roles::settlers::CDonkeyRole *self, uint32_t flags)
{
    game::roles::settlers::CDonkeyRole *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

bool CC_THISCALL S4R_CDonkeyRole_HasTableEntry(game::roles::settlers::CDonkeyRole *self)
{
    return self->HasTableEntry();
}

int CC_THISCALL S4R_CDonkeyRole_ReturnField34(game::roles::settlers::CDonkeyRole *self)
{
    const int result = self->ReturnField34();
    S4R_NO_TAIL_JUMP();
    return result;
}

int CC_THISCALL S4R_CDonkeyRole_ReturnField38(game::roles::settlers::CDonkeyRole *self)
{
    const int result = self->ReturnField38();
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CDonkeyRole_QueueStep(game::roles::settlers::CDonkeyRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

int32_t CC_THISCALL S4R_CDonkeyRole_CheckTarget(game::roles::settlers::CDonkeyRole *self, int32_t unused)
{
    const int32_t result = self->CheckTarget(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/**
 * @file CDonkeyRole.cpp
 * @brief CDonkeyRole (RTTI)
 * @details
 *   `src/game/roles/settlers/CDonkeyRole.cpp` (class CDonkeyRole, vtable 0x5C6D18, role id 0x14 = DONKEY)
 *   the donkey role, partly rebuilt. Rebuilt and hooked: Construct (0x448050, the factory's type 0x14: the base constructor, the vtable, the fields zeroed; the bytes past the struct written as raw offsets), GlobalValue (0x4480D0, slot 0), RoleId (0x4480B0, slot 18), IsIdle (0x4480C0), and 0x448580, 0x448670, 0x448820, 0x448590, and the target setter 0x449050 (SetTargetPos, not in a vtable; the catapult mixin's slot 4 calls it for role id 0x14). Original: the dump (0x4482F0, slot 1), the deleting destructor (0x4480E0, slot 2), the load constructor (0x448110), the step after a release (0x448A90, slot 9), the logic step (0x448850, slot 10), the job step (0x4486A0, slot 7), the handler (0x449490, slot 14), the check of slot 17 (0x4485E0), slot 33 (0x4493D0). Checked: checkrets 2127 hooks, 0 mismatches; seed traces identical with the constructor hook on and off for romans1, vikings1, mayans1 (6/6 each, fast start).
 */

/* CDonkeyRole.cpp - CDonkeyRole (CDonkeyRole.hpp), partial: 0x448050, 0x4480D0, 0x4480B0, 0x4480C0, 0x448580, 0x448670, 0x448820,
   0x448590, 0x449050. Not rebuilt yet: the dump (0x4482F0, slot 1), the deleting destructor (0x4480E0, slot 2), the load constructor
   (0x448110), the step after a release (0x448A90, slot 9), the logic step (0x448850, slot 10),
   the job step (0x4486A0, slot 7), the handler (0x449490, slot 14), the check of slot 17 (0x4485E0), slot 33 (0x4493D0).
   Rebuilt, not hooked yet: the field getters 0x448DD0 (ReturnField34) and 0x448EB0 (ReturnField38). */
#include "game/roles/SettlerRoleId.hpp"
#include "s4.h"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/CObjectList.hpp"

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
    char *s = reinterpret_cast<char *>(this);
    field3C = 0;
    *(uint32_t *)(s + 0x44) = 0;
    *(uint8_t *)(s + 0x68) = 0;
    *(uint32_t *)(s + 0x6C) = 0;
    *(uint32_t *)(s + 0x70) = 0;
    *(uint32_t *)(s + 0x74) = 0;
    *(uint8_t *)(s + 0x78) = 0;
    byte2C = 0;
    *(uint32_t *)(s + 0x50) = 0;
    *(uint32_t *)(s + 0x54) = 0;
    *(uint32_t *)(s + 0x5C) = 0;
    *(uint32_t *)(s + 0x60) = 0;
    field38 = 0;
    field34 = 0;
    *(uint16_t *)(s + 0x4C) = 0;
    *(uint16_t *)(s + 0x4A) = 0;
    field40 = 0;
    *(uint8_t *)(s + 0x2E) = 0;
    *(uint8_t *)(s + 0x2F) = 0;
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
    settler->field14 = (int)(((unsigned)settler->field14 & 0xFFFCDDFFu) | 0x4000u);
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
    char *s = reinterpret_cast<char *>(this);
    if (*(uint16_t *)(s + 0x4C) == 0) {
        return;
    }
    game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
    if (target != nullptr && *(reinterpret_cast<const uint8_t *>(target) + 0xA) != 1) {
        target = nullptr;
    }
    *(uint32_t *)(s + 0x18) = pos;
    if (*(uint8_t *)(s + 0x2F) != 0) {
        reinterpret_cast<game::simulation::MovingEntity *>(target)->WalkTo(static_cast<int>(pos), 0);
        BaseStepBody(target);
    }
}

/* 0x448D00 (thiscall, no arguments; ret 0; returns a bool): true when the first dword of one of the two 12-byte entries of
   the table at +0x54 is not zero. */
bool CDonkeyRole::HasTableEntry()
{
    const char *s = reinterpret_cast<const char *>(this);
    for (int i = 0; i < 2; ++i) {
        if (*(const uint32_t *)(s + 0x54 + i * 0xC) != 0) {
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

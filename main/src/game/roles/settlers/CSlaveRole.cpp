/* CSlaveRole.cpp - CSlaveRole (CSlaveRole.hpp): 0x45A270 (Construct), 0x45A2C0 (ScalarDelete), 0x45A2B0 (TypeId),
   0x45A2A0 (Kind), 0x45A420 (CleanWalk, slot 3), 0x45A470 (CreateWalk, slot 5), 0x45A430 (Reset, slot 11),
   0x45B050 (Slot15), 0x45AFA0 (Release, slot 16), 0x45AD90 (IsFree, slot 19).
   Not rebuilt (original code, see CSlaveRole.hpp): slot 1 0x45A390 (a debug dump to the ostream), slot 7 0x45A4A0
   (a state switch), slot 8 0x45A570 (a jump table), slot 9 0x45A840 (the release step: a state switch that sends the
   trace "SlaveRole: Target %i dies for %i" and calls slot 16 of the settler), slot 10 0x45A600 (the logic step, a jump
   table), slot 14 0x45A890 (the event switch), slot 33 0x45ADB0 (a large function over the target's data).
   The base constructor 0x4586C0 and the base destructor 0x45A2E0 (ISettlerRole) and 0x45B090 (unknown, see Release)
   are called as they are. */
#include "s4.h"
#include "game/roles/settlers/CSlaveRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_4586C0  ((void (CC_THISCALL *)(void *))0x004586C0)   /* ret 0: the ISettlerRole constructor (the base part) */
#define ORIG_45A2E0  ((void (CC_THISCALL *)(void *))0x0045A2E0)   /* ret 0: the ISettlerRole destructor body (vtable 0x5C67A8) */
#define ORIG_45B090  ((void (CC_THISCALL *)(void *))0x0045B090)   /* ret 0: not known yet, called first by Release */
#define ORIG_4F69B0  S4R_Trace                                    /* ret: the trace printf (0x4F69B0) */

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
    ORIG_4586C0(this);
    *reinterpret_cast<uintptr_t *>(this) = SLAVE_VTABLE;
    Dword2C() = SLAVE_WALK_NOTHING;
    field30 = -1;
    field34 = 0;
    return this;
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
        game::simulation::ObjectBase *target = ROLE_OBJECT_TABLE[word20];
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
#define ROLE_NO_TAIL_JUMP() __asm__ __volatile__("" ::: "memory")

CC_THISCALL game::roles::settlers::CSlaveRole *S4R_CSlaveRole_Ctor(game::roles::settlers::CSlaveRole *self)
{
    auto result = self->Construct();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::settlers::CSlaveRole *S4R_CSlaveRole_ScalarDelete(game::roles::settlers::CSlaveRole *self, unsigned flags)
{
    auto result = self->ScalarDelete(flags);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSlaveRole_TypeId(game::roles::settlers::CSlaveRole *self)
{
    auto result = self->TypeId();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSlaveRole_Kind(game::roles::settlers::CSlaveRole *self)
{
    auto result = self->Kind();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSlaveRole_CleanWalk(game::roles::settlers::CSlaveRole *self, game::simulation::ObjectBase *settler)
{
    self->CleanWalk(settler);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL game::movement::CWalking *S4R_CSlaveRole_CreateWalk(game::roles::settlers::CSlaveRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->CreateWalk(settler);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSlaveRole_Reset(game::roles::settlers::CSlaveRole *self, game::simulation::ObjectBase *settler)
{
    self->Reset(settler);
    ROLE_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CSlaveRole_Slot15(game::roles::settlers::CSlaveRole *self, int unused)
{
    auto result = self->Slot15(unused);
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSlaveRole_IsFree(game::roles::settlers::CSlaveRole *self)
{
    auto result = self->IsFree();
    ROLE_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_CSlaveRole_Release(game::roles::settlers::CSlaveRole *self, game::simulation::ObjectBase *settler, int value)
{
    auto result = self->Release(settler, value);
    ROLE_NO_TAIL_JUMP();
    return result;
}

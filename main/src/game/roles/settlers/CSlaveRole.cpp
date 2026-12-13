/* CSlaveRole.cpp - CSlaveRole (CSlaveRole.hpp): 0x45A270 (Construct), 0x45A2C0 (ScalarDelete), 0x45A2B0 (TypeId),
   0x45A2A0 (Kind), 0x45A420 (CleanWalk, slot 3), 0x45A470 (CreateWalk, slot 5), 0x45A430 (Reset, slot 11),
   0x45B050 (Slot15), 0x45AFA0 (Release, slot 16), 0x45AD90 (IsFree, slot 19).
   Rebuilt: slot 1 0x45A390 (the debug dump), slot 7 0x45A4A0 (the state switch), slot 8 0x45A570 (the counter step),
   slot 9 0x45A840 (the release step on the +0x5C cursor).
   Not rebuilt (original code, see CSlaveRole.hpp): slot 10 0x45A600 (the logic step, a jump table), slot 14 0x45A890
   (the event switch), slot 33 0x45ADB0 (a large function over the target's data).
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

/* original functions still called (their stack cleanup as in the disassembly) */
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

} // namespace settlers
} // namespace roles
} // namespace game

/* hook entry: 0x45A840 (thiscall, one argument: the settler; ret 4) */
CC_THISCALL void S4R_CSlaveRole_ReleaseStep(game::roles::settlers::CSlaveRole *self, void *settler)
{
    self->ReleaseStep(static_cast<game::simulation::ObjectBase *>(settler));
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

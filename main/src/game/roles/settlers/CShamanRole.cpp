/**
 * @file CShamanRole.cpp
 * @brief CShamanRole (RTTI, vtable 0x5C93A8; secondary 0x5C9390), derived from ISettlerRole; its stream loader calls the soldier's loader
 * @details
 *   `src/game/roles/settlers/CShamanRole.cpp` (with `CShamanRole.hpp`)
 *   Construct (0x459AF0), Load (0x459B80: CSoldierRole::Load 0x45B350 first, the two vtables, the version (unsigned): 1 reads nothing more, 2 reads +0x64, +0x6C, +0x70, 3 also +0x68, else ThrowSettlerLoadError), DestructorBody (0x459B60), ScalarDelete (0x459B40), TypeId (0x459B30), Kind (0x459B20), CreateWalk (0x45CFF0), BeginWalk (0x45B7D0), Release (0x45D010), SecondaryBase (0x45D050); hooked. Dump (slot 1, 0x459C60: the debug dump; its base dump 0x45B590 is still original); original: the goal, the state switch, the jump tables and the goal event (listed in the .cpp). Dump (slot 1, 0x459C60) is a debug dump: the 10 s direct load does not reach it (verified by reading and checkrets only). Checked: checkrets 2187 hooks, 0 mismatches; a direct load of 5-load-settlers (10 s): normal exit, no exception other than the file probes. The Load thunk did not run in that save (the log does not show a shaman), so it is verified by the stack check and by reading only.
 */

/* CShamanRole.cpp - CShamanRole (CShamanRole.hpp): 0x459AF0 (Construct), 0x459B60 (DestructorBody), 0x459B40
   (ScalarDelete), 0x459B30 (TypeId), 0x459B20 (Kind), 0x45CFF0 (CreateWalk, slot 5), 0x45B7D0 (BeginWalk, slot 11),
   0x45D010 (Release, slot 16), 0x45D050 (SecondaryBase, slot 22).
   0x459B80 (Load, the stream constructor, rebuilt), 0x459C60 (Dump, slot 1, the debug dump, rebuilt).
   Not rebuilt (original code, see CShamanRole.hpp): slot 3 0x45B710 (the
   goal of a settler with the cell marks), slot 7 0x459D10 (a state switch), slot 8 0x45BE40 (a jump table), slot 9
   0x45C550 (the release step), slot 10 0x45C1E0 (the logic step, a jump table), slot 14 0x459FC0 (the goal event),
   slot 27 0x45D060 (a jump table). Shared, not owned by this class (already rebuilt for CGeologistRole): slot 23 to 26 (0x452D90,
   0x452DA0, 0x452DB0, 0x452DD0), and slot 17 0x452DF0 (shared with CGeologistRole, not rebuilt).
   The original base constructor 0x45B200, the second base's destructor body 0x45B2D0 and the second base's slot 0
   (0x47B350, ret 0xC, thiscall) are called as they are. */
#include "s4.h"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/ObjectIds.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "msvc6_stream.h"

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_45B200  ((void (CC_THISCALL *)(void *))0x0045B200)   /* ret 0: the base part of the constructor */
#define ORIG_45B2D0  ((void (CC_THISCALL *)(void *))0x0045B2D0)   /* ret 0: the second base's destructor body (the original's tail jump) */
#define ORIG_45B350  ((void (CC_THISCALL *)(void *, void *))0x0045B350)   /* ret 4: the soldier's stream loader (hooked; CSoldierRole::Load) */
#define ORIG_45B590  ((void (CC_THISCALL *)(void *, void *))0x0045B590)   /* ret 4: the base's debug dump (not rebuilt) */
#define ORIG_476070  ((void (CC_THISCALL *)(void *, int, int))0x00476070) /* ret 8: a goal update of the manager at 0xA32A2C (not rebuilt) */
#define ORIG_420290  ((int (CC_THISCALL *)(void *))0x00420290)           /* ret 0: a cell index of an object (not rebuilt) */

#define SHAMAN_VTABLE          0x005C93A8   /* the primary vtable (+0x00) */
#define SHAMAN_VTABLE_BASE2    0x005C9390   /* the second base's vtable (+0x30) */
#define SHAMAN_TYPE_ID         GAME_VAR(int, 0x0062BEC4)  /* the role's type id (slot 0) */
#define SHAMAN_KIND            0x10                       /* the shaman's kind number (slot 18) */
#define SHAMAN_INIT_6C         GAME_VAR(int, 0x00731DD8)  /* copied to +0x6C by the constructor; meaning not known */
#define SHAMAN_SETTLER_FLAGS   ((const uint8_t *)0x0072E0B4)  /* one byte per settler type, or'ed into the settler's flags */
#define SHAMAN_WALK_FLAGS      0x32000   /* set on the settler by the start of a walk (BeginWalk), as the geologist's */

/* the state 0x1B of the role (+0x04); its meaning is not known. CSlaveRole.cpp uses the same value. */
#define ROLE_STATE_1B          0x1B

/* the object table entry of the target: its virtual slot 16 takes the settler's id (the release) */
#define OBJECT_VT_RELEASE      16   /* 0x40: one argument (the settler's id); the same slot CSlaveRole::Release calls */

namespace game {
namespace roles {
namespace settlers {

/* 0x459AF0 (thiscall, no arguments; ret 0; returns this) */
CShamanRole *CShamanRole::Construct()
{
    ORIG_45B200(this);
    *reinterpret_cast<uintptr_t *>(this) = SHAMAN_VTABLE;
    secondaryVtbl = reinterpret_cast<void *>(SHAMAN_VTABLE_BASE2);
    goalFlyingId = 0;
    goalFlyingSerial = 0;
    goalState = SHAMAN_INIT_6C;
    field70 = 0;
    return this;
}

/* 0x459B80 (thiscall, one argument: the stream; ret 4; returns this). Steps, as the original:
   1. The soldier's loader 0x45B350 on this and the stream.
   2. The vtables 0x5C93A8 at +0 and 0x5C9390 at +0x30.
   3. The version (unsigned): 1 reads nothing more; 2 reads +0x64 (unsigned), +0x6C and +0x70 (ints); 3 reads the same, then
      +0x68 (unsigned); any other version throws the settler exception. */
CShamanRole &CShamanRole::Load(msvc6::IStream &stream)
{
    ORIG_45B350(this, &stream);
    *reinterpret_cast<uintptr_t *>(this) = SHAMAN_VTABLE;
    secondaryVtbl = reinterpret_cast<void *>(SHAMAN_VTABLE_BASE2);

    unsigned version = 0;
    stream >> &version;
    if (version == 2 || version == 3) {
        stream >> reinterpret_cast<unsigned *>(&goalFlyingId);
        stream >> reinterpret_cast<int *>(&goalState);
        stream >> reinterpret_cast<int *>(&field70);
        if (version == 3)
            stream >> reinterpret_cast<unsigned *>(&goalFlyingSerial);
    } else if (version != 1) {
        game::roles::ThrowSettlerLoadError();
    }
    return *this;
}

/* 0x459C60 (slot 1, thiscall, one argument: the stream; ret 4). The original's order, as in the disassembly:
   1. the base dump 0x45B590 on the stream (called as it is);
   2. the fields, each with a space before it and after it: the tag 3, then +0x64 (unsigned), +0x6C (int), +0x70 (int),
      +0x68 (unsigned). The space and the value are separate operator<< calls, so the output has two spaces between fields. */
void CShamanRole::Dump(msvc6::OStream &stream)
{
    ORIG_45B590(this, &stream);
    stream << ' ' << 3u << ' ';
    stream << ' ' << static_cast<unsigned>(goalFlyingId) << ' ';
    stream << ' ' << goalState << ' ';
    stream << ' ' << field70 << ' ';
    stream << ' ' << static_cast<unsigned>(goalFlyingSerial) << ' ';
}

/* 0x459ED0 (thiscall, one argument: the settler; ret 4; returns 0, 1 or 2). Checks the goal flying entity (the shaman's
   goalFlyingId and goalFlyingSerial). If the entity still exists with the same serial, returns 0. Otherwise the goal is
   cleared (id and serial 0, state -1) and the settler's kind manager (0x64F0C0, vtable slot 6 with the settler's kind
   byte20 >> 4) gives an object: when there is none, the original 0x476070 runs with the settler's id and returns 2. When
   there is one, the cell of that object (0x420290) and the cell of the settler's position (the map width 0x6829A8 and the
   cell table at 0x681DFC) are compared by the low word of their 20-byte records (table 0x9040FC): equal returns 1, otherwise
   0x476070 runs and it returns 2. (The meaning of the tables and the manager is a guess.) */
int CShamanRole::CheckFlyingGoal(game::simulation::ObjectBase *settler)
{
    game::simulation::ObjectBase *goal = game::simulation::FlyingEntityOfId(goalFlyingId);
    if (goal != nullptr && goal->serial == goalFlyingSerial)
        return 0;
    goalFlyingId = 0;
    goalFlyingSerial = 0;
    goalState = -1;

    void *manager = *reinterpret_cast<void **>(0x0064F0C0);
    void **vtbl = *reinterpret_cast<void ***>(manager);
    void *obj = reinterpret_cast<void *(CC_THISCALL *)(void *, int)>(vtbl[6])(manager, settler->byte20 >> 4);
    if (obj == nullptr) {
        ORIG_476070(*reinterpret_cast<void **>(0x00A32A2C), settler->id, 0);
        return 2;
    }

    int cellOfObject = ORIG_420290(obj);
    const uint16_t *cells = *reinterpret_cast<const uint16_t **>(0x00681DFC);
    uint16_t objectRegion = cells[cellOfObject];

    int width = GAME_VAR(int, 0x006829A8);
    int x = settler->pos & 0xFFFF;
    int y = settler->pos >> 16;
    uint16_t positionRegion = cells[y * width + x];

    const uint32_t *records = reinterpret_cast<const uint32_t *>(0x009040FC);
    uint32_t a = records[positionRegion * 5];
    uint32_t b = records[objectRegion * 5];
    if (((a ^ b) & 0xFFFF) == 0)
        return 1;
    ORIG_476070(*reinterpret_cast<void **>(0x00A32A2C), settler->id, 0);
    return 2;
}

/* 0x459B60 (thiscall; ret 0). The original jumps to the second base's destructor body (0x45B2D0); here it is called. */
void CShamanRole::DestructorBody()
{
    *reinterpret_cast<uintptr_t *>(this) = SHAMAN_VTABLE;
    secondaryVtbl = reinterpret_cast<void *>(SHAMAN_VTABLE_BASE2);
    ORIG_45B2D0(this);
    /* no tail jump here either: the call keeps the body's own return */
    S4R_NO_TAIL_JUMP();
}

/* 0x459B40 (thiscall, one argument: the flags; ret 4) */
CShamanRole *CShamanRole::ScalarDelete(unsigned flags)
{
    DestructorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x459B30 (thiscall; ret 0) */
int CShamanRole::TypeId()
{
    return SHAMAN_TYPE_ID;
}

/* 0x459B20 (thiscall; ret 0) */
int CShamanRole::Kind()
{
    return SHAMAN_KIND;
}

/* 0x45CFF0 (thiscall, one argument: the settler; ret 4; returns the walk) */
game::movement::CWalking *CShamanRole::CreateWalk(game::simulation::ObjectBase *settler)
{
    int kind = (uint8_t)settler->byte20 >> 4;
    return game::movement::CWalking::Create(0, kind);
}

/* 0x45B7D0 (thiscall, one argument: the settler; ret 4) */
void CShamanRole::BeginWalk(game::simulation::ObjectBase *settler)
{
    word12 = settler->id;
    field50 = 0;
    settler->field14 |= SHAMAN_WALK_FLAGS | SHAMAN_SETTLER_FLAGS[settler->word0C];
    /* the walk's cleanup on the settler (0x526010, as CGeologistRole::BeginWalk; the original passes the settler here too) */
    reinterpret_cast<game::movement::CWalking *>(settler)->Reregister();
    /* the second base's slot 0 with (settler, -1, 0); the callee pops its three arguments (ret 0xC) */
    void *second = SecondaryBase();
    ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int, int))VFUNC(second, 0))(second, settler, -1, 0);
    state = ROLE_STATE_1B;
    goalEntry = GoalTable::Entry(settler->byte20 & 0xF, settler->word0C);
}

/* 0x45D010 (thiscall, two arguments: the settler, the value; ret 8). Returns 0 (the original's xor al, al). */
uint8_t CShamanRole::Release(game::simulation::ObjectBase *settler, int value)
{
    (void)value;
    if (word20 != 0) {
        game::simulation::ObjectBase *target = g_objects[word20];
        if (target != nullptr)
            ((void (CC_THISCALL *)(void *, int))VFUNC(target, OBJECT_VT_RELEASE))(target, (int)settler->id);
    }
    return 0;
}

/* 0x45D050 (thiscall; ret 0). The null check of the original is in the hook thunk (this is never null in C++). */
void *CShamanRole::SecondaryBase()
{
    return reinterpret_cast<char *>(this) + 0x30;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL game::roles::settlers::CShamanRole *S4R_CShamanRole_Ctor(game::roles::settlers::CShamanRole *self)
{
    auto result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x459B80 (thiscall, one argument: the stream; ret 4); returns the role */
CC_THISCALL void *S4R_CShamanRole_Load(game::roles::settlers::CShamanRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* hook entry: 0x459C60 (thiscall, one argument: the stream; ret 4) */
CC_THISCALL void S4R_CShamanRole_Dump(game::roles::settlers::CShamanRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CShamanRole_DestructorBody(game::roles::settlers::CShamanRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::settlers::CShamanRole *S4R_CShamanRole_ScalarDelete(game::roles::settlers::CShamanRole *self, unsigned flags)
{
    auto result = self->ScalarDelete(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CShamanRole_TypeId(game::roles::settlers::CShamanRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CShamanRole_Kind(game::roles::settlers::CShamanRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::movement::CWalking *S4R_CShamanRole_CreateWalk(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->CreateWalk(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CShamanRole_BeginWalk(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler)
{
    self->BeginWalk(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CShamanRole_Release(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler, int value)
{
    auto result = self->Release(settler, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CShamanRole_CheckFlyingGoal(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->CheckFlyingGoal(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void *S4R_CShamanRole_SecondaryBase(game::roles::settlers::CShamanRole *self)
{
    /* 0x45D050: the original tests ecx (this) for zero and returns 0 then */
    if (self == nullptr)
        return nullptr;
    auto result = self->SecondaryBase();
    S4R_NO_TAIL_JUMP();
    return result;
}

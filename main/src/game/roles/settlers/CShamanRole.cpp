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
#include "game/map/TileRecord.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/CGameClock.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/simulation/ObjectIds.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/RaceKind.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/movement/CWalking.hpp"
#include "msvc6_stream.h"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "resources/CGfxManager.hpp"
#include "game/map/HexDistance.hpp"
#include "game/objects/IFlyingEntity.hpp"
#include "game/CGameType.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CPile.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* original functions still called (their stack cleanup as in the disassembly) */
#define ORIG_45B2D0  ((void (CC_THISCALL *)(void *))0x0045B2D0)   /* ret 0: the second base's destructor body (the original's tail jump) */
#define ORIG_4B6E50  ((int (CC_CDECL *)(int, int, int, int, int, int))0x004B6E50) /* ret 0, cdecl: six values (kind, tag, x, y, flags, id); not rebuilt */
#define ORIG_47B780  ((void (CC_THISCALL *)(void *, void *, int, int))0x0047B780) /* ret 0xC: a step of the second base (not rebuilt) */

#define ORIG_45C600  ((void (CC_THISCALL *)(void *, void *, void *))0x0045C600) /* ret 8: CSoldierRole::ConvertEventIntoGoal; by address, the shaman is not a CSoldierRole */
#define ORIG_45BF10  ((void (CC_THISCALL *)(void *, void *, int, int, int))0x0045BF10) /* ret 0x10: a goal step with a position (not rebuilt) */
#define ORIG_474440  ((void (CC_THISCALL *)(void *, int, int, int, int, int))0x00474440) /* ret 0x14: fills a cell list of the walk (not rebuilt) */

#define ORIG_454590  ((int (CC_THISCALL *)(void *, int))0x00454590)  /* ret 4: the goal check of the settler by a value; returns the low byte used (not rebuilt) */
#define SHAMAN_JOB_KIND 0x11   /* the kind byte (+0xC) of a job list entry */

#define SHAMAN_GOAL_STEP_A     GAME_VAR(int, 0x00731DA8)  /* subtracted from the goal state for the tag 2 (meaning not known) */
#define SHAMAN_GOAL_STEP_B     GAME_VAR(int, 0x00731DB8)  /* subtracted from the goal state for the tag 7 (meaning not known) */
#define SHAMAN_MANAGER         GAME_VAR(void *, 0x0065FE28)   /* the manager of the goal positions (vtable slot 3) */

#define SHAMAN_VTABLE          0x005C93A8   /* the primary vtable (+0x00) */
#define SHAMAN_VTABLE_BASE2    0x005C9390   /* the second base's vtable (+0x30) */
#define SHAMAN_TYPE_ID         GAME_VAR(int, 0x0062BEC4)  /* the role's type id (slot 0) */
#define SHAMAN_INIT_6C         GAME_VAR(int, 0x00731DD8)  /* copied to +0x6C by the constructor; meaning not known */
#define SHAMAN_SETTLER_FLAGS   ((const uint8_t *)0x0072E0B4)  /* one byte per settler type, or'ed into the settler's flags */

/* the state 0x1B of the role (+0x04); its meaning is not known. CSlaveRole.cpp uses the same value. */
#define JOB_STATE_MODULO_LOW   0x10   /* state 16: UpdateJob's modulo case */
#define JOB_STATE_MODULO_HIGH  0x22   /* state 34: the same modulo case */
#define JOB_STATE_IDLE         0x18   /* state 24: nothing to do */
#define ROLE_STATE_1B          0x1B

/* the object table entry of the target: its virtual slot 16 takes the settler's id (the release) */
#define OBJECT_VT_RELEASE      16   /* 0x40: one argument (the settler's id); the same slot CSlaveRole::Release calls */

namespace game {
namespace roles {
namespace settlers {

/* 0x459AF0 (thiscall, no arguments; ret 0; returns this) */
CShamanRole *CShamanRole::Construct()
{
    S4R_CSoldierRole_Construct(reinterpret_cast<game::roles::settlers::CSoldierRole *>(this));
    *reinterpret_cast<uintptr_t *>(this) = SHAMAN_VTABLE;
    secondaryVtbl = reinterpret_cast<void *>(SHAMAN_VTABLE_BASE2);
    goalFlyingId = 0;
    goalFlyingSerial = 0;
    goalState = SHAMAN_INIT_6C;
    pos = 0;
    return this;
}

/* 0x459B80 (thiscall, one argument: the stream; ret 4; returns this). Steps, as the original:
   1. The soldier's loader 0x45B350 on this and the stream.
   2. The vtables 0x5C93A8 at +0 and 0x5C9390 at +0x30.
   3. The version (unsigned): 1 reads nothing more; 2 reads +0x64 (unsigned), +0x6C and +0x70 (ints); 3 reads the same, then
      +0x68 (unsigned); any other version throws the settler exception. */
CShamanRole &CShamanRole::Load(msvc6::IStream &stream)
{
    S4R_CSoldierRole_Load(reinterpret_cast<game::roles::settlers::CSoldierRole *>(this), &stream);
    *reinterpret_cast<uintptr_t *>(this) = SHAMAN_VTABLE;
    secondaryVtbl = reinterpret_cast<void *>(SHAMAN_VTABLE_BASE2);

    unsigned version = 0;
    stream >> &version;
    if (version == 2 || version == 3) {
        stream >> reinterpret_cast<unsigned *>(&goalFlyingId);
        stream >> reinterpret_cast<int *>(&goalState);
        stream >> &pos;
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
    reinterpret_cast<CSoldierRole *>(this)->Dump(stream);    /* 0x45B590 */
    stream << ' ' << 3u << ' ';
    stream << ' ' << static_cast<unsigned>(goalFlyingId) << ' ';
    stream << ' ' << goalState << ' ';
    stream << ' ' << pos << ' ';
    stream << ' ' << static_cast<unsigned>(goalFlyingSerial) << ' ';
}

/* 0x459D10 (slot 7, thiscall, one argument: the settler; ret 4). The goal step. If field50 is set, it is cleared, slot 10
   runs with the settler, and unless the settler's flags (+0x14) have 0x20000000, 0x470C70 runs with the settler and 1.
   Otherwise, when the goal state (+0x6C) is positive, the goal position (+0x70) is looked up: its cell, an object of
   kind 0x10 there with a state 7 or 0x14 (slot 15), and the cell flags of the object (+0x45 > +0x46) give tag 7; else the
   manager (0x65FE28, slot 3) gives tag 2 or fails. Then 0x4B6E50 (kind, tag, x, y, 0x10000001, the settler's id) decides
   the goal state step (-0x731DA8 for tag 2, -0x731DB8 for tag 7) and the second base's slot 4 runs and +0x70 is cleared.
   When the goal state is not positive, a flying goal (+0x64) is checked by 0x459ED0, and a result of 2 ends the step.
   The tail: when the settler's cell has the flag 4, the goal state is reset to 0x731DD8; then, unless the settler's
   +0x14 has 0x8000, 0x47B780 runs on the second base with the flag 0x10 when the step was not cancelled. The meaning of
   the tables and the manager is a guess. */
void CShamanRole::GoalStep(game::simulation::ObjectBase *settler)
{
    bool proceed = true;   /* the register bl of the original: 1 unless the step was cancelled */

    if (field50 != 0) {
        field50 = 0;
        void **vtbl = *reinterpret_cast<void ***>(this);
        reinterpret_cast<void (CC_THISCALL *)(void *, void *)>(vtbl[10])(this, settler);
        if (settler->HasNoFlag(ObjectFlags::OnUpdateList))
            S4R_ObjectBase_RegisterForLogicUpdate(reinterpret_cast<game::simulation::ObjectBase *>(settler), 1);
        return;
    }

    if (goalState > 0) {
        if (pos == 0) {
            proceed = false;
        } else {
            int x = pos.X();
            int y = pos.Y();
            int width = game::map::Landscape::Get().Size();
            uint16_t cell = ::game::map::Landscape::Get().ObjectStore()[y * width + x];
            game::simulation::ObjectBase *obj = cell != 0 ? CObjectList::Instance()[cell] : nullptr;
            int tag = 0;
            bool manager = true;
            if (obj != nullptr && static_cast<uint8_t>(obj->kind) == 0x10) {
                void **ovt = *reinterpret_cast<void ***>(obj);
                int state = reinterpret_cast<int (CC_THISCALL *)(void *)>(ovt[15])(obj);
                bool known = state == 7;
                if (!known) {
                    ovt = *reinterpret_cast<void ***>(obj);
                    known = reinterpret_cast<int (CC_THISCALL *)(void *)>(ovt[15])(obj) == 0x14;
                }
                if (known) {
                    uint8_t cl = static_cast<game::simulation::CPile *>(obj)->amountByte;
                    uint8_t al = static_cast<game::simulation::CPile *>(obj)->byte46;
                    if (cl > al) {
                        tag = 7;
                        manager = false;
                    }
                }
            }
            if (manager) {
                void *mgr = SHAMAN_MANAGER;
                void **mvtbl = *reinterpret_cast<void ***>(mgr);
                int r = reinterpret_cast<int (CC_THISCALL *)(void *, int *, int *, int)>(mvtbl[3])(mgr, &y, &y, 2);
                if (r == 0) {
                    proceed = false;
                    tag = 0;
                } else {
                    tag = 2;
                }
            }
            if (tag != 0) {
                int kind = static_cast<int>(settler->Player());
                int r = ORIG_4B6E50(kind, tag, pos.X(), pos.Y(), 0x10000001, settler->id);
                if (r > 0) {
                    if (tag == 2)
                        goalState -= SHAMAN_GOAL_STEP_A;
                    else
                        goalState -= SHAMAN_GOAL_STEP_B;
                    void *secondary = &secondaryVtbl;
                    void **svtbl = *reinterpret_cast<void ***>(secondary);
                    reinterpret_cast<void (CC_THISCALL *)(void *, void *)>(svtbl[4])(secondary, settler);
                    pos = 0;
                }
            }
        }
    } else if (static_cast<uint32_t>(goalFlyingId) > 0) {
        if (CheckFlyingGoal(settler) == 2)
            return;
    }

    /* the tail (0x459E74): the settler's cell flag 4 resets the goal state */
    const game::map::MapPosition spos(settler->pos);
    int cellIndex = game::map::Landscape::Get().Index(spos);
    if (game::map::Landscape::Get().CellFlags()[cellIndex] & 4)
        goalState = SHAMAN_INIT_6C;
    if (settler->HasFlag(ObjectFlags::Held))
        return;
    int flag = proceed ? 0x10 : 0;
    int value = game::CGameClock::Instance().GetTick();
    ORIG_47B780(&secondaryVtbl, settler, value, flag);
}

/* 0x459FC0 (slot 14, thiscall, two arguments: the object and the event; ret 8). The goal event: the event's type (+4) is
   0x1C: the goal flying entity (+0x64) becomes the event's id (+0xC); the object table entry of that id sets the serial
   (+0x68) and clears the goal position (+0x70), unless the object has the flag 0x4000000 (+0x14), which clears the three
   fields. Type 3: the position (+0xC) becomes the goal position (+0x70), then 0x45BF10 runs with 4 and 0x470C70 with 1.
   Then, for the 0x1C event and any other type, the generic step 0x45C600 runs with the object and the event. */
void CShamanRole::GoalEvent(void *object, int *event)
{
    int type = event[1];
    if (type == 3) {
        const game::map::MapPosition goal(event[3]);
        pos = goal;
        ORIG_45BF10(this, object, goal.X(), goal.Y(), 4);
        S4R_ObjectBase_RegisterForLogicUpdate(reinterpret_cast<game::simulation::ObjectBase *>(object), 1);
        return;
    }
    if (type == 0x1C) {
        int id = event[3];
        goalFlyingId = id;
        game::simulation::ObjectBase *obj = CObjectList::Instance()[id];
        if (obj != nullptr && obj->HasNoFlag(ObjectFlags::OutOfAction)) {
            goalFlyingSerial = obj->serial;
            pos = 0;
        } else {
            goalFlyingId = 0;
            goalFlyingSerial = 0;
            pos = 0;
        }
    }
    ORIG_45C600(this, object, event);
}

/* 0x459ED0 (thiscall, one argument: the settler; ret 4; returns 0, 1 or 2). Checks the goal flying entity (the shaman's
   goalFlyingId and goalFlyingSerial). If the entity still exists with the same serial, returns 0. Otherwise the goal is
   cleared (id and serial 0, state -1) and the settler's kind manager (0x64F0C0, vtable slot 6 with the settler's kind
   Player()) gives an object: when there is none, the original 0x476070 runs with the settler's id and returns 2. When
   there is one, the cell of that object (0x420290) and the cell of the settler's position (the map width 0x6829A8 and the
   cell table at 0x681DFC) are compared by the sector of their TileRecords: equal returns 1, otherwise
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
    void *obj = reinterpret_cast<void *(CC_THISCALL *)(void *, int)>(vtbl[6])(manager, settler->Player());
    if (obj == nullptr) {
        game::simulation::CMapObjectMgr::Current()->Kill(settler->id, 0);
        return 2;
    }

    int cellOfObject = static_cast<game::simulation::CBuilding *>(obj)->CellOfPoint4C();
    const uint16_t *cells = game::map::Landscape::Get().TileIds();
    uint16_t objectRegion = cells[cellOfObject];

    int width = game::map::Landscape::Get().Size();
    int x = settler->pos.X();
    int y = settler->pos.Y();
    uint16_t positionRegion = cells[y * width + x];

    if (::game::map::TileRecord::At(positionRegion).Sector() == ::game::map::TileRecord::At(objectRegion).Sector())
        return 1;
    game::simulation::CMapObjectMgr::Current()->Kill(settler->id, 0);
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
game::roles::SettlerRoleId CShamanRole::Kind()
{
    return game::roles::SettlerRoleId::SHAMAN;
}

/* 0x45CFF0 (thiscall, one argument: the settler; ret 4; returns the walk) */
game::movement::CWalking *CShamanRole::CreateWalk(game::simulation::ObjectBase *settler)
{
    int kind = (uint8_t)settler->Player();
    return game::movement::CWalking::Create(0, kind);
}

/* 0x45B7D0 (thiscall, one argument: the settler; ret 4) */
void CShamanRole::BeginWalk(game::simulation::ObjectBase *settler)
{
    word12 = settler->id;
    field50 = 0;
    settler->AddFlag(ObjectFlags::SettlerGoal | ObjectFlags::Bit16 | ObjectFlags::Bit17 | static_cast<ObjectFlags>(SHAMAN_SETTLER_FLAGS[settler->type]));
    /* the walk's cleanup on the settler (0x526010, as CGeologistRole::BeginWalk; the original passes the settler here too) */
    reinterpret_cast<game::movement::CWalking *>(settler)->Reregister();
    /* the second base's slot 0 with (settler, -1, 0); the callee pops its three arguments (ret 0xC) */
    void *second = SecondaryBase();
    ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int, int))VFUNC(second, 0))(second, settler, -1, 0);
    state = ROLE_STATE_1B;
    goalEntry = GoalTable::Entry(settler->Race(), settler->type);
}

/* 0x45D010 (thiscall, two arguments: the settler, the value; ret 8). Returns 0 (the original's xor al, al). */
uint8_t CShamanRole::Release(game::simulation::ObjectBase *settler, int value)
{
    (void)value;
    if (word20 != 0) {
        game::simulation::ObjectBase *target = CObjectList::Instance()[word20];
        if (target != nullptr)
            ((void (CC_THISCALL *)(void *, int))VFUNC(target, OBJECT_VT_RELEASE))(target, (int)settler->id);
    }
    return 0;
}

/* 0x45D050 (thiscall; ret 0). The null check of the original is in the hook thunk (this is never null in C++). */
void *CShamanRole::SecondaryBase()
{
    return &secondaryVtbl;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

/* the index table of the original at 0x45D0C0 (the word +0x0C minus 0x1E): 0 selects 0x5C, 1 selects 0x5D, 2 selects 0x5F,
   3 selects 0x5E, 4 is the default (1) */
static const uint8_t GOAL_WORD_CASE_TABLE[0x22] = {
    0, 1, 4, 0, 1, 4, 0, 1, 4, 0, 1, 4, 0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 0, 1
};

/* 0x45D060 (slot 27, stdcall, one argument: the settler; ret 4; returns the code): the settler is read from the stack (the
   object in ecx is not used). The goal word (+0x0C) minus 0x1E selects a case through GOAL_WORD_CASE_TABLE; words outside
   30 to 63 give 1. The meaning of the codes is not known (named after the value only). */
int game::roles::settlers::CShamanRole::GoalWordCode(game::simulation::ObjectBase *settler)
{
    const unsigned index = static_cast<unsigned>(settler->type) - 0x1E;
    if (index > 0x21) {
        return 1;
    }
    switch (GOAL_WORD_CASE_TABLE[index]) {
    case 0:
        return 0x5C;
    case 1:
        return 0x5D;
    case 2:
        return 0x5F;
    case 3:
        return 0x5E;
    default:
        return 1;
    }
}

/* 0x45BE40 (slot 8, thiscall, one argument: the settler; ret 4): the job update, by the state at +0x04. The states
   JOB_STATE_MODULO_LOW and JOB_STATE_MODULO_HIGH set the settler's byte +0x24 (MovingEntity::frame) to
   (word8 + frame) % frames. JOB_STATE_IDLE does nothing. ROLE_STATE_1B: when byte5 has bit 8 set, frame becomes 0;
   otherwise frame becomes the same remainder (or 1 when that is 0) and the settler step 0x479FF0 (original) runs with
   (word8 << 8) / duration. Any other state traces the message; the message text is the soldier's, copied by the original. */
void game::roles::settlers::CShamanRole::UpdateJob(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity *mover = static_cast<game::simulation::MovingEntity *>(settler);
    switch (state) {
    case JOB_STATE_MODULO_LOW:
    case JOB_STATE_MODULO_HIGH:
        mover->frame = static_cast<uint8_t>((word8 + mover->frame) % static_cast<uint8_t>(frames));
        break;
    case JOB_STATE_IDLE:
        break;
    case ROLE_STATE_1B:
        if ((byte5 & 8) != 0) {
            mover->frame = 0;
            break;
        }
        {
            const int remainder = (word8 + mover->frame) % static_cast<uint8_t>(frames);
            mover->frame = static_cast<uint8_t>(remainder != 0 ? remainder : 1);
            MovingOf(settler).ReduceStepRemaining((static_cast<int>(word8) << 8) / duration);
        }
        break;
    default:
        S4R_Trace("SoldierRole - UpdateJob unknown task!");
        break;
    }
}

/* 0x45B710 (slot 3, thiscall, one argument: the settler; ret 4): the goal entry of the walk. The settler's cell index is
   computed first (0x472930; its result is not used here). When the settler's position is on the map (x and y below the
   row width at 0x6829A8, and the position not zero) and field14 has no bit 0x8000, the walk is cleaned up (0x526010,
   CWalking::Reregister). Then goalEntry is the goal table entry of the settler's kind (byte +0x20 & 0xF) and its word +0x0C.
   When goalLookupFlag (+0x48) is set, the goal lookup (GoalTable::Lookup with that kind and the word at +2 of the entry's
   pointer) gives field50 = (the dword the result points to, at +4) + 8; otherwise field50 = 0. Last, the second base's
   slot 0 (0x47B350, not rebuilt) is called with the settler and secondaryArg3C, secondaryArg40. */
void game::roles::settlers::CShamanRole::SetGoalEntry(game::simulation::ObjectBase *settler)
{
    settler->CellIndex();
    const int pos = settler->pos;
    if (pos != 0) {
        const unsigned width = static_cast<unsigned>(game::map::Landscape::Get().Size());
        const game::map::MapPosition at(pos);
        const unsigned x = static_cast<unsigned>(at.X());
        const unsigned y = static_cast<unsigned>(at.Y());
        if (x < width && y < width && settler->HasNoFlag(ObjectFlags::Held)) {
            reinterpret_cast<game::movement::CWalking *>(settler)->Reregister();
        }
    }
    const game::RaceKind kind = settler->Race();
    goalEntry = game::roles::GoalTable::Entry(kind, settler->type);
    if (goalLookupFlag != 0) {
        const int result = game::roles::GoalTable::Lookup(
            static_cast<game::roles::GoalTable *>(ROLE_GOAL_OBJECT), kind, game::roles::GoalTable::Word(goalEntry, 2));
        const int32_t *target = *reinterpret_cast<int32_t *const *>(reinterpret_cast<uint8_t *>(result) + 4);
        field50 = *target + 8;
    } else {
        field50 = 0;
    }
    void *secondary = SecondaryBase();
    void **svtbl = *reinterpret_cast<void ***>(secondary);
    reinterpret_cast<void (CC_THISCALL *)(void *, void *, int, int)>(svtbl[0])(secondary, settler, secondaryArg3C, secondaryArg40);
}

namespace game::roles::settlers {
/* the cell list that 0x474440 fills for TakeJob: count, the index of the next entry (0x45C1E0 reads the entry at index,
   then moves the index on: index + 1 below count, else 0), then the entries */
struct CShamanJobCellList {
    int32_t count;
    int32_t index;
    int32_t entries[0x60];
};
}

/* the field at a byte offset of a raw object, for the fields the rebuild has no names for yet (used by TakeJob only) */
template <typename T>
static T &TakeJobField(void *base, unsigned offset)
{
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(base) + offset);
}

/* 0x4597F0 (slot 15, thiscall, one argument: the settler; ret 4; always returns 0): asks the own slot 16 (0x45D010)
   whether the settler is to be left alone (-1); when it is not, the settler's cell gives its record (the table at
   0x681DFC, the ecoSector of its TileRecord) and the eco sector of that index
   (the table at 0x7798A4). When the sector exists and its byte +0x12 equals the high nibble of the settler's byte +0x20,
   the sector's step (0x49A910) is called with the settler's word +0x0C and 1. The name follows that use. */
uint8_t game::roles::settlers::CShamanRole::StepSectorOfSettler(game::simulation::ObjectBase *settler)
{
    void **vtbl = *reinterpret_cast<void ***>(this);
    if (reinterpret_cast<uint8_t (CC_THISCALL *)(void *, void *, int)>(vtbl[16])(this, settler, -1) != 0) {
        return 0;
    }

    const int32_t cell = game::map::Landscape::Get().Index(settler->pos);
    const uint16_t record = game::map::Landscape::Get().TileIds()[cell];
    void *sector = game::ecosector::CEcoSectorManager::Instance().slots[::game::map::TileRecord::At(record).EcoSector()];
    if (sector == nullptr) {
        return 0;
    }

    const uint8_t sectorByte12 = *(static_cast<uint8_t *>(sector) + 0x12);
    if (sectorByte12 != (settler->Player())) {
        return 0;
    }
    reinterpret_cast<game::ecosector::CEcoSector *>(sector)->AddToWord24(settler->type, 1);
    return 0;
}

/* 0x458C10 (slot 6, thiscall, one argument: the settler; ret 4): the step after a move. Other than state 17 it calls
   the own slot 7 (the goal step). In state 17 it sets the flags of the walk, asks the walk object (+0x54 of the settler)
   for its step and passes the result to 0x454590; the low byte of that result goes to byte +0x05 and the state's flags
   pick the next call: the low nibble 6 or more draws a value from the random generator (the time object's +0x4C) and
   calls 0x470C70 with it, otherwise the settler's byte +0x5C +0x10 gives the value for 0x470C70. The meaning of the
   walk's steps is not known, so the function is named after its use. */
void game::roles::settlers::CShamanRole::StepTarget(game::simulation::ObjectBase *settler)
{
    if (state != 17) {
        void **vtbl = *reinterpret_cast<void ***>(this);
        reinterpret_cast<void (CC_THISCALL *)(void *, void *)>(vtbl[7])(this, settler);
        return;
    }

    MovingOf(settler).stepRemaining = 0;
    frames = 1;
    void *walker = MovingOf(settler).walker;
    void **walkerVtbl = *reinterpret_cast<void ***>(walker);
    reinterpret_cast<void (CC_THISCALL *)(void *, int, int)>(walkerVtbl[2])(walker, -1, 0);

    walker = MovingOf(settler).walker;
    walkerVtbl = *reinterpret_cast<void ***>(walker);
    const int pos = static_cast<int>(MovingOf(settler).pos);
    const int result = reinterpret_cast<int (CC_THISCALL *)(void *, int)>(walkerVtbl[3])(walker, pos);

    const uint8_t low = static_cast<uint8_t>(ORIG_454590(settler, result));
    byte5 = static_cast<int8_t>(low);

    if ((low & 0xF) >= 6) {
        MovingOf(settler).frame = 0;
        const int value = static_cast<int>(game::CGameType::Running().random.Next() & 3) + 1;
        S4R_ObjectBase_RegisterForLogicUpdate(reinterpret_cast<game::simulation::ObjectBase *>(settler), value);
        return;
    }

    const uint8_t fromInfo = MovingOf(settler).task->record.frames;
    frames = static_cast<int8_t>(fromInfo);
    MovingOf(settler).frame = 0;
    MovingOf(settler).stepRemaining = 0xFF;
    if (fromInfo > 1) {
        S4R_ObjectBase_RegisterForLogicUpdate(reinterpret_cast<game::simulation::ObjectBase *>(settler), fromInfo - 1);
    } else {
        S4R_ObjectBase_RegisterForLogicUpdate(reinterpret_cast<game::simulation::ObjectBase *>(settler), 1);
    }
}

/* 0x45C1E0 (slot 10, thiscall, one argument: the settler; ret 4): the job step of the shaman, by the state at +0x04:
   7 to 9 move the walk to the next entry of a cell list (byte +0x24 gets the step count, the list is 0x474440's),
   10 sets the job flag and tests the cell (0x585FC0), 16 and 34 set the settler's byte +0x44 to the direction to the
   object at the job word (0x51BBE0), 17 runs the second base's step with -1, 24 unregisters and runs the object's step
   by its kind; any other state traces the message. Fields without a name are read by TakeJobField at their offsets. */
void game::roles::settlers::CShamanRole::TakeJob(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity *mover = static_cast<game::simulation::MovingEntity *>(settler);
    const uint16_t origWord26 = MovingOf(settler).gfxJob;
    const uint8_t origByte24 = mover->frame;
    const int32_t argument = field50 != 0 ? field50 : static_cast<int32_t>(reinterpret_cast<uintptr_t>(&MovingOf(settler).task->record));
    S4R_ISettlerRole_SetCursor(static_cast<game::roles::ISettlerRole *>(this), settler,
                               reinterpret_cast<const game::tasks::CEntityTask *>(static_cast<uintptr_t>(argument)));

    switch (state) {
    case 7:
    case 8:
    case 9: {
        const int32_t localArg = state == 9 ? 0x500000 : (state == 8 ? 0x200000 : 0x100000);
        state = ROLE_STATE_1B;
        MovingOf(settler).action = game::EntityAction::Walk;
        if (origWord26 == MovingOf(settler).gfxJob && origByte24 >= 1 &&
            origByte24 < static_cast<uint8_t>(frames)) {
            mover->frame = origByte24;
        } else {
            mover->frame = 1;
        }
        const int32_t x = TakeJobField<int16_t>(this, 0x0E);
        const int32_t y = TakeJobField<int16_t>(this, 0x10);
        byte5 = static_cast<int8_t>(0x80);
        CShamanJobCellList list = {};
        ORIG_474440(&list, x, y, 1, 1, settler->pos);
        const int32_t entry = list.entries[list.index];
        list.index = list.index < list.count ? list.index + 1 : 0;
        const int16_t high = static_cast<int16_t>(entry >> 16);
        const int16_t low = static_cast<int16_t>(entry & 0xFFFF);
        TakeJobField<int16_t>(this, 0x10) = high;
        TakeJobField<int16_t>(this, 0x0E) = low;
        const int32_t pos = static_cast<int32_t>(high) * 0x10000 + low;
        void *secondary = SecondaryBase();
        void **svtbl = *reinterpret_cast<void ***>(secondary);
        reinterpret_cast<void (CC_THISCALL *)(void *, void *, int, int)>(svtbl[0])(secondary, settler, pos, localArg);
        break;
    }
    case 10: {
        state = ROLE_STATE_1B;
        MovingOf(settler).action = game::EntityAction::Walk;
        S4R_ObjectBase_RegisterForLogicUpdate(reinterpret_cast<game::simulation::ObjectBase *>(settler), 1);
        mover->frame = 1;
        byte5 = 1;
        /* the original ends in the same way (byte5 is 1) whatever the lookup returns, so only the call is kept */
        S4R_GfxSettlerFirstJob(resources::CGfxManager::Current(), static_cast<unsigned>(settler->Race()), settler->type);
        break;
    }
    case 16:
    case 34: {
        MovingOf(settler).action = game::EntityAction::InPlace;
        S4R_ObjectBase_RegisterForLogicUpdate(reinterpret_cast<game::simulation::ObjectBase *>(settler), static_cast<int8_t>(duration));
        const int32_t settlerPos = settler->pos;
        game::simulation::ObjectBase *jobObject = CObjectList::Instance()[static_cast<uint16_t>(word22)];
        const int32_t targetPos = jobObject->pos;
        const int32_t dx = (targetPos & 0xFFFF) - (settlerPos & 0xFFFF);
        const int32_t dy = (targetPos >> 16) - (settlerPos >> 16);
        MovingOf(settler).heading = game::map::HexDirection(dx, dy);
        break;
    }
    case 17: {
        state = ROLE_STATE_1B;
        MovingOf(settler).action = game::EntityAction::None;
        S4R_ObjectBase_RegisterForLogicUpdate(reinterpret_cast<game::simulation::ObjectBase *>(settler), 1);
        void *secondary = SecondaryBase();
        void **svtbl = *reinterpret_cast<void ***>(secondary);
        reinterpret_cast<void (CC_THISCALL *)(void *, void *, int, int)>(svtbl[0])(secondary, settler, -1, 0);
        break;
    }
    case 24: {
        MovingOf(settler).action = game::EntityAction::InPlace;
        S4R_CMapObjectMgr_UnregisterFromLogicUpdate(game::simulation::CMapObjectMgr::Current(), MovingOf(settler).logicUpdateSlot, settler->id);
        S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(settler));
        const uint32_t cell = settler->CellIndex();
        ::game::map::Landscape::Get().CellWords()[cell] = 0;
        settler->AddFlag(ObjectFlags::Held);
        game::simulation::ObjectBase *object = CObjectList::Instance()[static_cast<uint16_t>(word20)];
        if (object == nullptr) {
            void **roleVtbl = *reinterpret_cast<void ***>(this);
            reinterpret_cast<void (CC_THISCALL *)(void *, void *, int)>(roleVtbl[16])(this, settler, -1);
            break;
        }
        switch (static_cast<uint8_t>(object->kind)) {
        case 2:
        case 4: {
            void **objVtbl = *reinterpret_cast<void ***>(object);
            reinterpret_cast<void (CC_THISCALL *)(void *, int)>(objVtbl[32])(object, settler->id);
            break;
        }
        case 8: {
            void *sub = static_cast<game::simulation::CBuilding *>(object)->role;
            void **subVtbl = *reinterpret_cast<void ***>(sub);
            reinterpret_cast<void (CC_THISCALL *)(void *, void *, int)>(subVtbl[19])(sub, object, settler->id);
            break;
        }
        case 64: {
            void *made = S4R_FlyingEntityOfId(static_cast<int>(static_cast<uint16_t>(word20)));
            S4R_IFlyingEntity_AddPassenger(reinterpret_cast<game::simulation::IFlyingEntity *>(made), settler->id);
            break;
        }
        default:
            break;
        }
        break;
    }
    default:
        S4R_Trace("SoldierJob - TakeJob unknown task");
        break;
    }
}

/* 0x45C550 (slot 9, ret 4): the job list step. The current entry is the settler's word at +0x5C and the list head the settler's
   word at +0x58 (the original reads both from the settler argument, not from the role). When the current entry is a job
   (SHAMAN_JOB_KIND), only the slot 10 step runs, and only when field50 is set. Otherwise the step moves the settler's +0x5C to
   the next entry; that entry is taken as the new current one when it is a flagged job, the list holds more than 2 entries and
   it is within distance 3 of the old entry (S4R_HexDistance, 0x51BCA0, is the original's distance). Then field50 is cleared and slot 10 runs. */
void game::roles::settlers::CShamanRole::AdvanceJob(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    game::tasks::EntityTaskNode *current = mover.task;
    if (current->record.type == SHAMAN_JOB_KIND) {
        if (field50 != 0) {
            field50 = 0;
            void **vtbl = *reinterpret_cast<void ***>(this);
            reinterpret_cast<void (CC_THISCALL *)(void *, void *)>(vtbl[10])(this, settler);
        }
        return;
    }
    const int curX = static_cast<int16_t>(current->record.x);
    const int curY = static_cast<int16_t>(current->record.y);
    game::tasks::EntityTaskNode *next = current->next;
    mover.task = next;
    game::tasks::EntityTaskList *head = mover.taskList;
    if (next->record.type == SHAMAN_JOB_KIND && (next->record.x & 1) != 0 && head->size > 2) {
        /* the first entry of the task list */
        game::tasks::EntityTaskNode *entry = head->sentinel->next;
        const int dx = static_cast<int16_t>(entry->record.x) - curX;
        const int dy = static_cast<int16_t>(entry->record.y) - curY;
        if (S4R_HexDistance(dx, dy) > 3)
            mover.task = entry;
    }
    field50 = 0;
    void **vtbl = *reinterpret_cast<void ***>(this);
    reinterpret_cast<void (CC_THISCALL *)(void *, void *)>(vtbl[10])(this, settler);
}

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
    auto result = static_cast<int>(self->Kind());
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

CC_THISCALL void S4R_CShamanRole_GoalStep(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler)
{
    self->GoalStep(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CShamanRole_GoalEvent(game::roles::settlers::CShamanRole *self, void *object, int *event)
{
    self->GoalEvent(object, event);
    S4R_NO_TAIL_JUMP();
}

int CC_STDCALL S4R_CShamanRole_GoalWordCode(game::simulation::ObjectBase *settler)
{
    int result = game::roles::settlers::CShamanRole::GoalWordCode(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CShamanRole_UpdateJob(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler)
{
    self->UpdateJob(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CShamanRole_SetGoalEntry(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler)
{
    self->SetGoalEntry(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_CShamanRole_StepSectorOfSettler(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->StepSectorOfSettler(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CShamanRole_StepTarget(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler)
{
    self->StepTarget(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CShamanRole_TakeJob(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler)
{
    self->TakeJob(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CShamanRole_AdvanceJob(game::roles::settlers::CShamanRole *self, game::simulation::ObjectBase *settler)
{
    self->AdvanceJob(settler);
    S4R_NO_TAIL_JUMP();
}

/* 0x45A050 (slot 3 of the second base's vtable 0x5C9390; three arguments: the settler, the target id (a), one unused; ret 0xC;
   returns eax). It runs on the primary object (this): the sub-object's fields are this's fields at +0x30 (its [sub+0x3C] is
   goalState, [sub+0x20] field50, [sub+0x30] goalEntry, [sub+0x34] goalFlyingId). Steps, as the original:
   1. goalState -= the global at 0x731DC8.
   2. The goal lookup (the settler's race index, the goal entry's word at byte 2) gives r; field50 = the dword that r + 4 points to,
      plus 8; the word at field50 + 0x10 is set to the target id.
   3. The primary's virtual slot 10 runs on the settler (by the vtable), then the word at field50 + 0x10 is cleared.
   4. The target's serial is read (0 when there is no target). When goalFlyingId is not 0, CheckFlyingGoal runs; a nonzero result
      is returned as it is.
   5. A null target, or one with the flag 0x4000000, returns eax as the original leaves it: 0 when CheckFlyingGoal ran, else the
      target's pointer.
   6. The logic object at CLogic +0x20 gets its slot 3 with (8, 5, the settler's id, (goalFlyingId << 16) | a, the serial).
   7. The logic sender at CLogic +0x24 gets its slot 4 with (0x4C, 0x54, x, y, 5, 0, 1), x the low word and y the high word
      (signed) of the target's position. Its eax is returned.
   Bug of the original kept: the target is used without a null check after step 5 (the sends read its position). */
uint32_t game::roles::settlers::CShamanRole::SecondarySlot3(game::simulation::ObjectBase *settler, uint32_t targetId)
{
    goalState -= GAME_VAR(int32_t, 0x00731DC8);

    const uint16_t word = game::roles::GoalTable::Word(goalEntry, 2);
    const int32_t lookup = game::roles::GoalTable::Lookup(static_cast<game::roles::GoalTable *>(ROLE_GOAL_OBJECT),
                                                          settler->Race(), word);
    const uint8_t *lookupEntry = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(static_cast<uint32_t>(lookup)));
    const uint32_t lookupTarget = *reinterpret_cast<const uint32_t *>(lookupEntry + 4);
    field50 = static_cast<int32_t>(*reinterpret_cast<const uint32_t *>(static_cast<uintptr_t>(lookupTarget)) + 8u);
    *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(static_cast<uint32_t>(field50)) + 0x10) = static_cast<uint16_t>(targetId);

    ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))VFUNC(this, 10))(this, settler);
    *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(static_cast<uint32_t>(field50)) + 0x10) = 0;

    const game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
    const uint32_t targetSerial = target != nullptr ? static_cast<uint32_t>(target->serial) : 0u;

    const bool checked = goalFlyingId != 0;
    if (checked) {
        const int32_t check = CheckFlyingGoal(settler);
        if (check != 0)
            return static_cast<uint32_t>(check);
    }
    const uint32_t eaxAfterGoal = checked ? 0u : static_cast<uint32_t>(reinterpret_cast<uintptr_t>(target));

    game::simulation::ObjectBase *object = CObjectList::Instance()[targetId];
    if (object == nullptr || (game::simulation::Bits(object->flags) & 0x04000000u) != 0)
        return eaxAfterGoal;

    void *logic = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x20);
    const uint32_t packed = (static_cast<uint32_t>(goalFlyingId) << 16) | targetId;
    ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t))VFUNC(logic, 3))(
        logic, 8u, 5u, static_cast<uint32_t>(settler->id), packed, targetSerial);

    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&object->pos);
    const uint32_t x = pos & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(pos) >> 16;
    void *sender = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x24);
    return ((uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, int32_t, uint32_t, uint32_t, uint32_t))VFUNC(sender, 4))(
        sender, 0x4Cu, 0x54u, x, y, 5u, 0u, 1u);
}

CC_THISCALL uint32_t S4R_CShamanRole_SecondarySlot3(void *sub, game::simulation::ObjectBase *settler, uint32_t targetId, uint32_t unused)
{
    (void)unused;
    uint32_t result = game::roles::settlers::CShamanRole::PrimaryOfSecondary(sub)->SecondarySlot3(settler, targetId);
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

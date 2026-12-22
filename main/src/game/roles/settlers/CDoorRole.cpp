/**
 * @file CDoorRole.cpp
 * @brief CDoorRole (RTTI, vtable 0x5C6EA4, role id 0x15 DOOR)
 * @details
 *   `src/game/roles/settlers/CDoorRole.cpp` (with `CDoorRole.hpp`)
 *   the door's load 0x449940 (thiscall, the stream; ret 4, hooked): the base load (ISettlerRole::Load 0x458710), then the vtable, then the dword version, which must be 1 (else the invalid-map error, as the original). Rebuilt with the virtual slots 0, 3, 5 to 11, 14, 16, 17 and 18. Not rebuilt: the dump (0x449A60, slot 1) and the deleting destructor (0x449A30, slot 2). Checked: `checkrets.py` 2160 hooks, 0 mismatches; a 10 s direct load of the save `5-load-settlers` reaches the main loop and exits normally.
 */

/* CDoorRole.cpp - CDoorRole (CDoorRole.hpp): 0x449940 (Load), 0x449A30 (ScalarDeleting, slot 2), 0x449A00, 0x4499F0, 0x449AC0,
   0x4499C0, 0x4499D0, 0x444A80, 0x449A10, 0x449A20, 0x449A90, 0x4499E0, 0x449B70, 0x449B40, 0x449AE0, 0x449A60 (the dump,
   slot 1). Not rebuilt: the destructor body 0x449A50 is called by its address; the base dump 0x458920 likewise. */
#include "game/roles/SettlerRoleId.hpp"
#include "s4.h"
#include "game/roles/settlers/CDoorRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/objects/CBuilding.hpp"
#include "msvc6_stream.h"

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* the role id of the door (the value of slot 18) */

/* the global that limits the settler's health (0x449A90 copies it, 0x449AE0 compares it as a dword; the owner is not known) */
#define DOOR_LIMIT_GLOBAL     GAME_VAR(uint32_t, 0x0072C3E8)

/* the global of slot 0 (-1 until the game sets it; the owner is not known) */
#define DOOR_GLOBAL_VALUE     GAME_VAR(int, 0x006296F8)

/* the settler flag bit set by the goal events (SETTLER_FLAG_HANDLED in RoleConstants.hpp) and the manager task of a door */
#define DOOR_TICKS_MANAGER     0xF

/* original functions still called */

/* 0x458920 (thiscall, one argument: the stream; ret 4): ISettlerRole's dump (slot 1 of its vtable), not rebuilt */
#define ORIG_458920(s, st) ((void (CC_THISCALL *)(void *, void *))0x00458920)(s, st)

namespace game {
namespace roles {
namespace settlers {

/* 0x449A30 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. The body
   0x449A50 is called by its address (it stores the vptr 0x5C67A8 at +0 and returns), then the object is freed with bit 0 of
   the flags (operator delete 0x5AFEF6, cdecl). */
CDoorRole *CDoorRole::ScalarDeleting(unsigned flags)
{
    ((void (CC_THISCALL *)(void *))0x00449A50)(this);
    if ((flags & 1) != 0)
        ((void (CC_CDECL *)(void *))0x005AFEF6)(this);
    return this;
}

/* 0x449A60 (thiscall, one argument: the stream; ret 4). The base dump runs first, then ' ', 1 (unsigned), ' '. */
void CDoorRole::Dump(msvc6::OStream &stream)
{
    ORIG_458920(this, &stream);
    stream << ' ' << 1u << ' ';
}

/* 0x449A00 (thiscall, no arguments; ret 0) */
int CDoorRole::GlobalValue()
{
    return DOOR_GLOBAL_VALUE;
}

/* 0x4499F0 (thiscall, no arguments; ret 0) */
int CDoorRole::RoleId()
{
    return static_cast<int>(game::roles::SettlerRoleId::DOOR);
}

/* 0x449AC0 (thiscall, one argument: the settler; ret 4) */
void CDoorRole::Unlink(game::simulation::ObjectBase *settler)
{
    if (settler != nullptr)
        settler->Reregister();
}

/* 0x4499C0 (thiscall, one argument; ret 4) */
int CDoorRole::Slot5(int unused)
{
    (void)unused;
    return 0;
}

/* 0x4499D0 (thiscall, one argument; ret 4) */
void CDoorRole::Slot7(int unused)
{
    (void)unused;
}

/* 0x444A80 (thiscall, one argument; ret 4) */
void CDoorRole::Slot8(int unused)
{
    (void)unused;
}

/* 0x449A10 (thiscall, one argument: the settler; ret 4) */
void CDoorRole::ReleaseStep(game::simulation::ObjectBase *settler)
{
    (void)settler;
}

/* 0x449A20 (thiscall, one argument: the settler; ret 4) */
void CDoorRole::LogicStep(game::simulation::ObjectBase *settler)
{
    (void)settler;
}

/* 0x449A90 (thiscall, one argument: the settler; ret 4). Null settler: nothing. */
void CDoorRole::Assign(game::simulation::ObjectBase *settler)
{
    if (settler == nullptr)
        return;
    word12 = settler->id;
    settler->Reregister();
    settler->health = (uint8_t)DOOR_LIMIT_GLOBAL;
}

/* 0x4499E0 (thiscall, two arguments: the settler, the event; ret 8) */
void CDoorRole::HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev)
{
    (void)settler;
    (void)ev;
}

/* 0x449B70 (thiscall, two arguments: the settler, the value; ret 8). Returns false (al = 0) in every case. */
uint8_t CDoorRole::Release(game::simulation::ObjectBase *settler, int value)
{
    (void)value;
    if (word20 != 0) {
        game::simulation::ObjectBase *target = CObjectList::Instance()[word20];
        /* the target building's role */
        void *manager = static_cast<game::simulation::CBuilding *>(target)->role;
        ((void (CC_THISCALL *)(void *, int))VFUNC(manager, 20))(manager, (int)settler->id);
    }
    return 0;
}

/* 0x449B40 (thiscall, one argument: the value; ret 4). Returns the value. */
int CDoorRole::CheckTask(int value)
{
    if (value > 0) {
        game::simulation::ObjectBase *target = CObjectList::Instance()[word12];
        if (target->HasNoFlag(ObjectFlags::EventHandled))
            target->RegisterForLogicUpdate(DOOR_TICKS_MANAGER);
    }
    return value;
}

/* 0x449AE0 (thiscall, one argument: the settler; ret 4). The goal entry is the 44-byte entry of the settler's kind (playerAndRace & 0xF)
   and its word0C; the byte at its +2 is the limit of the settler's health. */
void CDoorRole::CountGoal(game::simulation::ObjectBase *settler)
{
    const game::RaceKind kind = settler->Race();
    uint8_t *entry = GoalTable::Entry(kind, settler->type);

    /* the settler's health (virtual slot 10 of ObjectBase, GetHealth) */
    unsigned count = ((unsigned (CC_THISCALL *)(void *))VFUNC(settler, 10))(settler);
    if (count < entry[2]) {
        if (count < DOOR_LIMIT_GLOBAL)
            settler->health = (uint8_t)(settler->health + 1);
        settler->RegisterForLogicUpdate(DOOR_TICKS_MANAGER);
    }
}

/* 0x449940 (thiscall, one argument: the stream; ret 4). The original's SEH frame is not needed: the base load and the
   version read throw the same invalid-map error. The base load (0x458710) reads the settler fields, then the vtable is
   CDoorRole's, then the dword version must be 1 (the original checks it with cmp 1 and throws on anything else). */
CDoorRole &CDoorRole::Load(msvc6::IStream &stream)
{
    ISettlerRole::Load(stream);
    *reinterpret_cast<void **>(this) = (void *)0x005C6EA4;
    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        game::roles::ThrowSettlerLoadError();
    return *this;
}

}
}
}

/* the hook entry (thiscall, one argument: the stream; ret 4). Returns the object (eax in the original). */
void *CC_THISCALL S4R_CDoorRole_Load(game::roles::settlers::CDoorRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL int S4R_CDoorRole_GlobalValue(game::roles::settlers::CDoorRole *self)
{
    return self->GlobalValue();
}

CC_THISCALL int S4R_CDoorRole_RoleId(game::roles::settlers::CDoorRole *self)
{
    return self->RoleId();
}

CC_THISCALL void S4R_CDoorRole_Unlink(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler)
{
    self->Unlink(settler);
}

CC_THISCALL int S4R_CDoorRole_Slot5(game::roles::settlers::CDoorRole *self, int unused)
{
    return self->Slot5(unused);
}

CC_THISCALL void S4R_CDoorRole_Slot7(game::roles::settlers::CDoorRole *self, int unused)
{
    self->Slot7(unused);
}

CC_THISCALL void S4R_CDoorRole_Slot8(game::roles::settlers::CDoorRole *self, int unused)
{
    self->Slot8(unused);
}

CC_THISCALL void S4R_CDoorRole_ReleaseStep(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler)
{
    self->ReleaseStep(settler);
}

CC_THISCALL void S4R_CDoorRole_LogicStep(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
}

CC_THISCALL void S4R_CDoorRole_Assign(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler)
{
    self->Assign(settler);
}

CC_THISCALL void S4R_CDoorRole_HandleEvent(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
}

CC_THISCALL uint8_t S4R_CDoorRole_Release(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler, int value)
{
    return self->Release(settler, value);
}

CC_THISCALL int S4R_CDoorRole_CheckTask(game::roles::settlers::CDoorRole *self, int value)
{
    return self->CheckTask(value);
}

CC_THISCALL void S4R_CDoorRole_CountGoal(game::roles::settlers::CDoorRole *self, game::simulation::ObjectBase *settler)
{
    self->CountGoal(settler);
}

CC_THISCALL void S4R_CDoorRole_Dump(game::roles::settlers::CDoorRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::settlers::CDoorRole *S4R_CDoorRole_ScalarDeleting(game::roles::settlers::CDoorRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/*
 * ObjectBase.cpp - ObjectBase (ObjectBase.hpp): the constructor 0x4724C0, and the task of 0x470C70.
 */
#include "s4.h"
#include "game/ObjectBase.hpp"
#include "game/ObjectIds.hpp"

namespace game::simulation {

#define OBJECT_BASE_VTBL ((void *)0x005CBEE0)
#define OBJECT_MANAGER   GAME_VAR(void *, 0x00A32A2C)   /* CMapObjectMgr (the object system, 0x4767E0 is its method) */

/* 0x4724C0 (thiscall, one argument) */
ObjectBase *ObjectBase::Construct(int id)
{
    serial = -1;
    this->id = (uint16_t)id;
    kind = ObjectKind::None;
    word0C = 0;
    field10 = 0;
    field14 = 0;
    pos = 0;
    field1C = 0xFFFF;
    byte20 = 0;
    byte21 = 0;
    vtbl = OBJECT_BASE_VTBL;
    RegisterObject(id, this, true);
    return this;
}

/* 0x470C70 (thiscall, one argument; ret 4): the result of the object manager's 0x4767E0 (arg, the object's id) goes to
   the dword at +0x30 (MovingEntity's dword30) */
void ObjectBase::SetTaskByManager(int arg)
{
    int result = ((int (CC_THISCALL *)(void *, int, int))0x004767E0)(OBJECT_MANAGER, arg, (int)id);
    *(int *)((char *)this + 0x30) = result;
}

/* 0x470CA0 (thiscall, no arguments; ret 0): the object manager's 0x476940 gets the task at +0x30 and the id; then +0x30 = -1.
   Name a guess from the call (the release partner of SetTaskByManager). */
void ObjectBase::ClearTaskByManager()
{
    ((void (CC_THISCALL *)(void *, int, int))0x00476940)(OBJECT_MANAGER, *(int *)((char *)this + 0x30), (int)id);
    *(int *)((char *)this + 0x30) = -1;
}

/* 0x4729F0 (fastcall, the object in ecx; ret 0): the slot 14 (UnregisterAndHold) of the object, called through its
   vtable (a subclass may have its own slot 14), unless the flag 0x8000 of the dword at +0x14 is set */
void ObjectBase::UnregisterUnlessHeld()
{
    if ((field14 & 0x8000) == 0)
        ((void (CC_THISCALL *)(void *))VFUNC(this, 14))(this);   /* a tail call: the callee decides the cleanup */
}

}

/* the hook entries */
game::simulation::ObjectBase *CC_THISCALL S4R_ObjectBase_Construct(game::simulation::ObjectBase *self, int id) { return self->Construct(id); }

void CC_THISCALL S4R_ObjectBase_SetTaskByManager(game::simulation::ObjectBase *self, int arg) { self->SetTaskByManager(arg); }

void CC_THISCALL S4R_ObjectBase_ClearTaskByManager(game::simulation::ObjectBase *self) { self->ClearTaskByManager(); }

void CC_THISCALL S4R_ObjectBase_UnregisterUnlessHeld(game::simulation::ObjectBase *self) { self->UnregisterUnlessHeld(); }

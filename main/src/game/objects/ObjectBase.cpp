/**
 * @file ObjectBase.cpp
 * @brief ObjectBase (guess: the base of the shared object table entries, vtable 0x5CBEE0)
 * @details
 *   the constructor 0x4724C0 (`Construct`): the fields (serial -1 until registered, id, flag, word at +0xC, position at +0x18, 0xFFFF at +0x1C), then `CObjectList::Register`. Checked: 657 calls in a Romans 1 start (all object kinds share it; temporary counter, removed). The task helpers 0x470C70 (`RegisterForLogicUpdate`, the manager's 0x4767E0 into +0x30) and 0x470CA0 (`UnregisterFromLogicUpdate`, the manager's 0x476940 releases +0x30 and the id, then +0x30 = -1; the manager stays original, a boundary). Hooked; romans1 seed trace identical with it skipped and on (7 / 7 lines), but a temporary log showed the release is not reached in romans1 without input; it waits for a catapult or ship fight (the user's map).
 */

/*
 * ObjectBase.cpp - ObjectBase (ObjectBase.hpp): the constructor 0x4724C0, and the task of 0x470C70.
 */
#include "s4.h"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/movement/CWalking.hpp"
#include "game/simulation/ObjectProperties.hpp"
#include "game/movement/WalkRegistry.hpp"
#include "game/objects/ObjectKind.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {


/* 0x4724C0 (thiscall, one argument) */
ObjectBase *ObjectBase::Construct(int id)
{
    serial = -1;
    this->id = (uint16_t)id;
    kind = ObjectKind::None;
    this->type = 0;
    aiMember = nullptr;
    this->flags = ObjectFlags{};
    pos = 0;
    cellLinks = kNotListed;
    playerAndRace = 0;
    health = 0;
    vtbl = Vtable();
    CObjectList::Instance().Register(id, this, true);
    return this;
}

/* 0x470C70 (thiscall, one argument; ret 4): the slot CMapObjectMgr::RegisterForLogicUpdate answers goes to
   the dword at +0x30 (MovingEntity's logicUpdateSlot) */
void ObjectBase::RegisterForLogicUpdate(int arg)
{
    LogicUpdateSlot() = CMapObjectMgr::Current()->RegisterForLogicUpdate(arg, (int)id);
}

/* 0x470CA0 (thiscall, no arguments; ret 0): the object manager's 0x476940 gets the task at +0x30 and the id; then +0x30 = -1.
   Name a guess from the call (the release partner of RegisterForLogicUpdate). */
void ObjectBase::UnregisterFromLogicUpdate()
{
    S4R_CMapObjectMgr_UnregisterFromLogicUpdate(CMapObjectMgr::Current(), LogicUpdateSlot(), (int)id);
    LogicUpdateSlot() = -1;
}

/* 0x4729F0 (fastcall, the object in ecx; ret 0): the slot 14 (UnregisterAndHold) of the object, called through its
   vtable (a subclass may have its own slot 14), unless the flag 0x8000 of the dword at +0x14 is set */
void ObjectBase::UnregisterUnlessHeld()
{
    if (this->HasNoFlag(ObjectFlags::Held))
        ((void (CC_THISCALL *)(void *))VFUNC(this, 14))(this);   /* a tail call: the callee decides the cleanup */
}

}

/* the hook entries */
game::simulation::ObjectBase *CC_THISCALL S4R_ObjectBase_Construct(game::simulation::ObjectBase *self, int id) { return self->Construct(id); }

void CC_THISCALL S4R_ObjectBase_RegisterForLogicUpdate(game::simulation::ObjectBase *self, int arg) { self->RegisterForLogicUpdate(arg); }

void CC_THISCALL S4R_ObjectBase_UnregisterFromLogicUpdate(game::simulation::ObjectBase *self) { self->UnregisterFromLogicUpdate(); }

void CC_THISCALL S4R_ObjectBase_UnregisterUnlessHeld(game::simulation::ObjectBase *self) { self->UnregisterUnlessHeld(); }

/* 0x526010 (cdecl): see ObjectBase.hpp. The cell-list header is shared with CWalking. */
namespace game::simulation {

void ObjectBase::Reregister()
{
    /* the registry works on the header, the first member of the object */
    game::movement::WalkRegistry::Reregister(hdr);
}

}

/**
 * @file ObjectBase_Members.cpp
 * @brief ObjectBase (guess, see above)
 * @details
 *   `src/game/objects/ObjectBase_Members.cpp` (with `ObjectBase.hpp`)
 *   ReplaceField10 (0x472850, thiscall, one argument; ret 4, hooked): when field10 holds an object it is released through 0x507EE0 (original, other subsystem) and freed with game_delete, then field10 takes the argument. ReleaseIdInManager (0x472A30, thiscall, no arguments; ret 0, hooked): calls the object manager at 0x62C8DC, slot 7 (+0x1C), with this object's id as an unsigned word. The name follows the call only; the manager's slot 7 is not identified. Boundary (original): 0x507EE0 and the manager at 0x62C8DC. Not rebuilt here: 0x472B10 loads a different class (vtable 0x5C2524), so it is not an ObjectBase function. Checked: checkrets 2149 hooks, 0 mismatches; dark-test seed with the hooks skipped and on IDENTICAL (not known to reach these paths).
 */

/*
 * ObjectBase_Members.cpp - the two member functions of ObjectBase that are neither vtable slots nor the constructor:
 * ReplaceField10 (0x472850) and ReleaseIdInManager (0x472A30).
 */
#include "s4.h"
#include "game/objects/ObjectBase.hpp"
#include "game/OwnedMembersRelease.hpp"

namespace game::simulation {

/* the object manager at 0x62C8DC; its slot 7 (+0x1C) takes an object id (the same global as the roles' ROLE_MANAGER_OBJ) */
#define OBJECT_RELEASE_MANAGER GAME_VAR(void *, 0x0062C8DC)
/* 0x507EE0 (thiscall, no arguments; ret 0): releases the content of an owned object (the field10 owner's body). Other
   subsystem, kept original. */
#define OBJECT_RELEASE_FIELD10(p) game::ReleaseOwnedMembers((p))

/* 0x472850 (thiscall, one argument; ret 4): when field10 holds an object it is released (0x507EE0) and freed (game_delete),
   then field10 takes the argument (also when it was empty) */
void ObjectBase::ReplaceField10(void *value)
{
    if (field10 != 0) {
        void *old = reinterpret_cast<void *>(static_cast<uintptr_t>(static_cast<uint32_t>(field10)));
        OBJECT_RELEASE_FIELD10(old);
        game_delete(old);
    }
    field10 = static_cast<int>(reinterpret_cast<uintptr_t>(value));
}

/* 0x472A30 (thiscall, no arguments; ret 0): the object manager's slot 7 (+0x1C) gets this object's id, as an unsigned word */
void ObjectBase::ReleaseIdInManager()
{
    void *manager = OBJECT_RELEASE_MANAGER;
    ((void (CC_THISCALL *)(void *, int))VFUNC(manager, 7))(manager, static_cast<int>(id));
}

}

/* the hook entries */
void CC_THISCALL S4R_ObjectBase_ReplaceField10(game::simulation::ObjectBase *self, void *value)
{
    self->ReplaceField10(value);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

void CC_THISCALL S4R_ObjectBase_ReleaseIdInManager(game::simulation::ObjectBase *self)
{
    self->ReleaseIdInManager();
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

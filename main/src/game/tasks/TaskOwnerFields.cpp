/* game/tasks/TaskOwnerFields.cpp - accessors and setters of the task owner, the object at +0x64 of a task target (class not named yet).
   GetDwordAt40 (0x449340, thiscall, no arguments; returns the dword at +0x40).
   SetByteAt2E (0x449350) and SetByteAt2F (0x449360), thiscall with one byte argument (ret 4), store the byte at +0x2E and +0x2F.
   SetPtrAt34 (0x448DC0) stores the pointer at +0x34 of the object.
   SetOwnerValue (0x4492D0) writes byte +0x46 of the kind-1 object, at the owner dword +0x30: 5 for value 0, 10 for 3 and 4; then +0x40.
   It is called from ArmOwnerValueA/B in ObjectTaskArm.cpp.
   The thunks take the byte and dword arguments as unsigned and store the low byte where the original does. Unverified original
   behaviour, kept: a missing or wrong-kind object is written as null (crash or write at a small address).
   Checked: checkrets 0 mismatches; romans1 identical (6 of 7 lines compared); random-map runs through. Logic checked against the
   disassembly of 0x448DC0 and 0x4492D0. */
#include "msvc6.h"
#include "game/tasks/TaskOwnerFields.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/EntityAction.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"
#include "game/objects/MovingEntity.hpp"

using game::simulation::CObjectList;
using game::simulation::ObjectBase;
using game::simulation::ObjectKind;
using game::simulation::MovingEntity;
using game::roles::settlers::CDonkeyRole;

namespace {

/* the owner of these fields is the donkey role */
CDonkeyRole &Donkey(void *self)
{
    return *static_cast<CDonkeyRole *>(self);
}


/* the kind-1 object of an id, else null (the original's test: byte +0xA equal to 1) */
ObjectBase *KindOneOf(unsigned id)
{
    ObjectBase *object = CObjectList::Instance()[id];
    if (object == nullptr)
        return nullptr;
    return (object->kind == ObjectKind::Settler) ? object : nullptr;
}

}

namespace game::tasks {

/* 0x449340 (thiscall, no arguments; ret 0) */
uint32_t GetDwordAt40(void *self)
{
    return static_cast<uint32_t>(Donkey(self).taskState);
}

/* 0x449350 (thiscall, one argument; ret 4) */
void SetByteAt2E(void *self, uint8_t value)
{
    Donkey(self).byte2E = value;
}

/* 0x449360 (thiscall, one argument; ret 4) */
void SetByteAt2F(void *self, uint8_t value)
{
    Donkey(self).byte2F = value;
}

/* 0x448DC0 (thiscall, one argument; ret 4) */
void SetPtrAt34(void *self, uint32_t value)
{
    Donkey(self).firstTargetId = static_cast<int>(value);
}

/* 0x4492D0 (thiscall, one argument; ret 4) */
void SetOwnerValue(void *self, uint32_t value)
{
    CDonkeyRole &role = Donkey(self);
    if (value == 0)
    {
        if (role.firstTargetId != 0)
            SetPtrAt34(self, value);
        static_cast<MovingEntity *>(KindOneOf(role.donkeyId))->action = game::EntityAction::Walk;
    }
    else if (value == 3 || value == 4)
    {
        static_cast<MovingEntity *>(KindOneOf(role.donkeyId))->action = game::EntityAction::InPlace;
    }
    role.taskState = static_cast<int>(value);
}

}

CC_THISCALL uint32_t S4R_TaskOwnerFields_GetDwordAt40(void *self)
{
    return game::tasks::GetDwordAt40(self);
}

CC_THISCALL void S4R_TaskOwnerFields_SetByteAt2E(void *self, unsigned value)
{
    game::tasks::SetByteAt2E(self, static_cast<uint8_t>(value));
}

CC_THISCALL void S4R_TaskOwnerFields_SetByteAt2F(void *self, unsigned value)
{
    game::tasks::SetByteAt2F(self, static_cast<uint8_t>(value));
}

CC_THISCALL void S4R_TaskOwnerFields_SetPtrAt34(void *self, unsigned value)
{
    game::tasks::SetPtrAt34(self, value);
}

CC_THISCALL void S4R_TaskOwnerFields_SetOwnerValue(void *self, unsigned value)
{
    game::tasks::SetOwnerValue(self, value);
}

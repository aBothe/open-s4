/* game/tasks/ObjectTaskArm.cpp - the task arming functions and the kind handlers. The object is CObjectList::Instance()[id] (CObjectList).
   Owner class not named; the owner is the object that the task dispatcher passes (dispatcher A: 0x43C630).

   ArmObjectTaskA (0x43F7C0) and ArmObjectTaskB (0x43F810), thiscall, one argument (the id; ret 4): set a flag byte and an id dword of
   the owner (+0x27C/+0x278 and +0x27D/+0x280), then write +0xB8 of the object g_objects[id] (4 or 3) through SetDwordB8 (0x468BC0,
   see ObjectByteFields.cpp).

   HandleKindOne (0x43FEE0, thiscall, the id; ret 4), the kind-1 handler that the dispatcher calls. It removes the pair (id, 1) with
   KeyPairRemove (0x43D230), reads +0xB8 of g_objects[id] (kind 2 or 4 only, else null) through the getter 0x468BD0, then: value 2
   decrements the owner dword +0x2B0 when the target byte +0xBD is set and its dword +0x120 is 2, and arms task A; value 1 arms task B.
   Logic checked line by line against the disassembly of 0x43FEE0.

   HandleKindTwo (0x440850) and HandleKindThree (0x4410C0), the kind-2 and kind-3 handlers of dispatcher A. They use:
   ArmOwnerValueA/B (0x440200, 0x440240: set a flag and an id on the owner, then SetOwnerValue 4 or 3 on the owner of the kind-1
   object); ArmPendingA/B (0x440BC0, 0x440C10: set a flag and id, then SetPending138 4 or 3 on the kind 2/4 target, treated as a
   CCart-layout object); CellObjectIdOf (0x4401A0: the id at the packed position of an object, cell word table 0x681E08, width
   0x6829A8); SetPtrAt34 and SetOwnerValue (in TaskOwnerFields.cpp). Logic checked against the disassembly of 0x440850, 0x4410C0,
   0x4401A0, 0x440200, 0x440240, 0x440BC0 and 0x440C10.

   PendingOrCellIdFour (0x440B30, thiscall, one object argument; ret 4): returns the owner dword +0x290 when nonzero; otherwise the id
   of the cell object of the argument (the CellObjectIdOf lookup) when that object is kind 4 with type word 5, else 0.
   HasPendingOrCellIdFour (0x440B10) is the bool of it. Its callers are in 0x440920, which is not rebuilt yet.

   Unverified original behaviour, kept: when the object is missing or its kind (byte +0xA) is not the expected one, the original reads
   or writes a null object (address 0xB8 or a small address), so it would fault there; the callers are expected to pass valid ids.
   Checked: checkrets 0 mismatches; romans1 identical (6 of 7 lines compared); random-map runs through. */
#include "game/map/Landscape.hpp"
#include "msvc6.h"
#include "game/tasks/ObjectTaskArm.hpp"
#include "game/simulation/ObjectByteFields.hpp"
#include "game/objects/CTransportShip.hpp"
using game::simulation::CTransportShip;
#include "game/tasks/KeyPairList.hpp"
#include "game/tasks/TaskOwnerFields.hpp"
#include "game/objects/CCart.hpp"
#include "game/objects/CSettler.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/buildings/CTradingBuildingRole.hpp"
#include "game/roles/settlers/CDonkeyRole.hpp"

using game::roles::buildings::CTradingBuildingRole;
using game::simulation::VehicleKind;

using game::simulation::SettlerKind;

using game::simulation::CObjectList;
using game::simulation::ObjectBase;
using game::simulation::ObjectKind;
using game::simulation::CCart;

namespace {

/* the object that gets the value: the object of the id when its kind (byte +0xA) is 2 or 4, else null */
ObjectBase *TaskTargetOf(ObjectBase *object)
{
    if (object == nullptr)
        return nullptr;
    const ObjectKind kind = object->kind;
    return (kind == ObjectKind::VehicleAlt || kind == ObjectKind::Vehicle) ? object : nullptr;
}

/* the kind-1 object of an id, else null */
ObjectBase *KindOneOf(unsigned id)
{
    ObjectBase *object = CObjectList::Instance()[id];
    if (object == nullptr)
        return nullptr;
    return (object->kind == ObjectKind::Settler) ? object : nullptr;
}

/* the kind-8 object of an id, else null */
ObjectBase *KindEightOf(unsigned id)
{
    ObjectBase *object = CObjectList::Instance()[id];
    if (object == nullptr)
        return nullptr;
    return (object->kind == ObjectKind::Building) ? object : nullptr;
}

/* the task owner of the kind-1 object of an id: its dword +0x64 (the original reads it from a null object when the id is not
   kind 1: unverified, see the header) */
void *OwnerOfKindOne(unsigned id)
{
    return static_cast<game::simulation::CSettler *>(KindOneOf(id))->role;
}

/* the dispatcher passes a trading building's role */
CTradingBuildingRole &Trading(void *self)
{
    return *static_cast<CTradingBuildingRole *>(self);
}

}

namespace game::tasks {

/* 0x43F7C0 (thiscall, the id; ret 4) */
void ArmObjectTaskA(void *self, unsigned id)
{
    Trading(self).hasShipTarget = 1;
    Trading(self).shipTargetId = static_cast<int32_t>(id);
    SetDwordB8(TaskTargetOf(CObjectList::Instance()[id]), 4);
}

/* 0x43F810 (thiscall, the id; ret 4) */
void ArmObjectTaskB(void *self, unsigned id)
{
    Trading(self).shipSweepPending = 1;
    Trading(self).preferredShipId = static_cast<int32_t>(id);
    SetDwordB8(TaskTargetOf(CObjectList::Instance()[id]), 3);
}

/* 0x43FEE0 (thiscall, the id; ret 4). The original calls the getter 0x468BD0 twice (for the value-2 test and, when that fails,
   for the value-1 test). The getter has no side effects and nothing writes +0xB8 in between, so one read gives the same result.
   Fixed here (BUGS.md 267): an id that names no ship ends after the pair is removed; the original reads +0xB8 of null. */
void HandleKindOne(void *self, unsigned id)
{
    ObjectBase *target = TaskTargetOf(CObjectList::Instance()[id]);
    KeyPairRemove(self, id, 1);
    if (target == nullptr)
        return;
    uint32_t state = GetDwordB8(target);
    if (state == 2)
    {
        CTransportShip *t = static_cast<CTransportShip *>(target);
        if (t->signedCountMode != 0 && t->targetIdSelector == 2)
            --Trading(self).requestCount;
        ArmObjectTaskA(self, id);
    }
    else if (state == 1)
    {
        ArmObjectTaskB(self, id);
    }
}

/* 0x440200 (thiscall, the id; ret 4) */
void ArmOwnerValueA(void *self, unsigned id)
{
    Trading(self).hasDonkeyTarget = 1;
    Trading(self).donkeyTargetId = static_cast<int32_t>(id);
    SetOwnerValue(OwnerOfKindOne(id), 4);
}

/* 0x440240 (thiscall, the id; ret 4) */
void ArmOwnerValueB(void *self, unsigned id)
{
    Trading(self).donkeySweepPending = 1;
    Trading(self).secondDonkeyTargetId = static_cast<int32_t>(id);
    SetOwnerValue(OwnerOfKindOne(id), 3);
}

/* 0x440BC0 (thiscall, the id; ret 4). The target is a CCart-layout object (SetPending138 at 0x461B80 is its method). */
void ArmPendingA(void *self, unsigned id)
{
    Trading(self).hasCartTarget = 1;
    Trading(self).cartTargetId = static_cast<int32_t>(id);
    static_cast<CCart *>(TaskTargetOf(CObjectList::Instance()[id]))->SetPending138(4);
}

/* 0x440C10 (thiscall, the id; ret 4) */
void ArmPendingB(void *self, unsigned id)
{
    Trading(self).carrierHandOverPending = 1;
    Trading(self).carrierId = static_cast<int32_t>(id);
    static_cast<CCart *>(TaskTargetOf(CObjectList::Instance()[id]))->SetPending138(3);
}

/* 0x4401A0 (thiscall, one argument; ret 4) */
uint32_t CellObjectIdOf(void *object)
{
    const uint32_t position = static_cast<uint32_t>(static_cast<const game::simulation::CBuilding *>(object)->point4C);
    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t *cells = ::game::map::Landscape::Get().CellWords();
    const int32_t row = static_cast<int32_t>(position) >> 16;
    const int32_t column = static_cast<int32_t>(position & 0xFFFF);
    const uint32_t id = cells[width * row + column];
    if (id == 0)
        return 0;
    const ObjectBase *found = CObjectList::Instance()[id];
    if (found->kind != ObjectKind::Settler || found->settlerKind != SettlerKind::Donkey)
        return 0;
    return id;
}

/* 0x440850 (thiscall, the id; ret 4) */
void HandleKindTwo(void *self, unsigned id)
{
    void *owner = OwnerOfKindOne(id);
    KeyPairRemove(self, id, 2);
    const uint32_t state = GetDwordAt40(owner);
    if (state == 2)
    {
        const unsigned selfId = Trading(self).ownerId;
        const uint32_t cellId = CellObjectIdOf(KindEightOf(selfId));
        if (cellId == id)
            ArmOwnerValueA(self, id);
    }
    else if (GetDwordAt40(owner) == 1)
    {
        ArmOwnerValueB(self, id);
    }
}

/* 0x440B30 (thiscall, one argument; ret 4) */
uint32_t PendingOrCellIdFour(void *self, void *object)
{
    const uint32_t pending = static_cast<uint32_t>(Trading(self).cartTargetId);
    if (pending != 0)
        return pending;
    const uint32_t position = static_cast<uint32_t>(static_cast<const game::simulation::CBuilding *>(object)->point4C);
    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t *cells = ::game::map::Landscape::Get().CellWords();
    const int32_t row = static_cast<int32_t>(position) >> 16;
    const int32_t column = static_cast<int32_t>(position & 0xFFFF);
    const uint32_t id = cells[width * row + column];
    if (id == 0)
        return 0;
    const ObjectBase *found = CObjectList::Instance()[id];
    if (found->kind != ObjectKind::VehicleAlt || found->vehicleKind != VehicleKind::Cart)
        return 0;
    return id;
}

/* 0x440B10 (thiscall, one argument; ret 4) */
bool HasPendingOrCellIdFour(void *self, void *object)
{
    return PendingOrCellIdFour(self, object) != 0;
}

/* 0x4410C0 (thiscall, the id; ret 4) */
void HandleKindThree(void *self, unsigned id)
{
    ObjectBase *target = TaskTargetOf(CObjectList::Instance()[id]);
    KeyPairRemove(self, id, 3);
    const int32_t state = static_cast<CCart *>(target)->GetPending138();
    if (state == 2)
    {
        ArmPendingA(self, id);
    }
    else if (static_cast<CCart *>(target)->GetPending138() == 1)
    {
        ArmPendingB(self, id);
    }
}

}

CC_THISCALL uint32_t S4R_ObjectTaskArm_PendingOrCellIdFour(void *self, void *object)
{
    return game::tasks::PendingOrCellIdFour(self, object);
}

CC_THISCALL bool S4R_ObjectTaskArm_HasPendingOrCellIdFour(void *self, void *object)
{
    return game::tasks::HasPendingOrCellIdFour(self, object);
}

CC_THISCALL void S4R_ObjectTaskArm_A(void *self, unsigned id)
{
    game::tasks::ArmObjectTaskA(self, id);
}

CC_THISCALL void S4R_ObjectTaskArm_B(void *self, unsigned id)
{
    game::tasks::ArmObjectTaskB(self, id);
}

CC_THISCALL void S4R_ObjectTaskHandler_KindOne(void *self, unsigned id)
{
    game::tasks::HandleKindOne(self, id);
}

CC_THISCALL void S4R_ObjectTaskArm_OwnerA(void *self, unsigned id)
{
    game::tasks::ArmOwnerValueA(self, id);
}

CC_THISCALL void S4R_ObjectTaskArm_OwnerB(void *self, unsigned id)
{
    game::tasks::ArmOwnerValueB(self, id);
}

CC_THISCALL void S4R_ObjectTaskArm_PendingA(void *self, unsigned id)
{
    game::tasks::ArmPendingA(self, id);
}

CC_THISCALL void S4R_ObjectTaskArm_PendingB(void *self, unsigned id)
{
    game::tasks::ArmPendingB(self, id);
}

CC_THISCALL uint32_t S4R_ObjectTaskArm_CellObjectIdOf(void *unused, void *object)
{
    (void)unused;
    return game::tasks::CellObjectIdOf(object);
}

CC_THISCALL void S4R_ObjectTaskHandler_KindTwo(void *self, unsigned id)
{
    game::tasks::HandleKindTwo(self, id);
}

CC_THISCALL void S4R_ObjectTaskHandler_KindThree(void *self, unsigned id)
{
    game::tasks::HandleKindThree(self, id);
}

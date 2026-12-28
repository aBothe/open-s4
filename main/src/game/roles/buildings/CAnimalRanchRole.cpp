/* CAnimalRanchRole.cpp - CAnimalRanchRole (CAnimalRanchRole.hpp): 0x41CFE0 (TypeId), 0x41CFD0 (Kind), 0x41CFF0 (ScalarDeleting),
   0x41D010 (Destruct, the body of the scalar deleting destructor), 0x41D050 (Dump, slot 1), 0x41D0B0 (SetTableEntry, slot 7),
   0x41D0C0 (Slot6), 0x41D140 (Slot3, the state machine).
   Not rebuilt (original code): the slots shared with CWorkUpBuildingRole (0x444500 slot 5, 0x41CF20 slot 10,
   0x4449D0 slot 11, 0x444730 slot 13, 0x4446A0 slot 14, 0x444340 slot 17, 0x444970 slot 18, 0x444790 slot 22,
   0x41CF30 slot 23). The constructor is the factory 0x424C25 (original). */
#include "game/roles/buildings/CWorkUpBuildingRole.hpp"
#include "s4.h"
#include "msvc6.h"
#include "game/EntityConstants.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/buildings/CAnimalRanchRole.hpp"
#include "game/roles/buildings/CWorkUpBuildingRole.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/objects/CPile.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/CGameType.hpp"
#include "resources/CGfxManager.hpp"
#include "game/map/Landscape.hpp"

/* the table entry of the role (+0x178, the field the work-up role names tableEntry; the IBuildingRole part both classes share) */
static inline const uint8_t *RanchTableEntry(const game::roles::buildings::CAnimalRanchRole *self)
{
    return static_cast<const uint8_t *>(reinterpret_cast<const game::roles::buildings::CWorkUpBuildingRole *>(self)->tableEntry);
}

/* the GFX job of the object: 0x586090 with its race (low nibble of +0x20) and its type word (+0x0C), read at the call */
static inline int RanchFirstJob(game::simulation::ObjectBase *obj)
{
    return S4R_GfxBuildingJobFirst(resources::CGfxManager::Current(), static_cast<int>(obj->Race()), obj->type);
}

/* game globals and original functions */
#define ANIMAL_KIND       3                              /* the kind number (slot 28), a guess */

namespace game {
namespace roles {
namespace buildings {

/* 0x41CFE0 (thiscall, no arguments; ret 0) */
int CAnimalRanchRole::TypeId()
{
    return CAnimalRanchRole::GlobalTypeId();
}

/* 0x41CFD0 (thiscall, no arguments; ret 0) */
int CAnimalRanchRole::Kind()
{
    return ANIMAL_KIND;
}

/* 0x41D010 (thiscall, no arguments; ret 0): the destructor body */
void CAnimalRanchRole::Destruct()
{
    CALL_OPERATOR_DELETE(buffer);
    buffer = nullptr;
    field188 = 0;
    field18C = 0;
    vtable = reinterpret_cast<void *>(game::roles::IBuildingRole::kVtable);
}

/* 0x41D0B0 (thiscall, one argument: the object; ret 4): virtual slot 7. The original pushes the object and calls
   CWorkUpBuildingRole::SetTableEntry (0x444030) with this still in ecx, so that member runs on this object's IBuildingRole part
   (+0x178, the same offset in both classes). Called here through the reinterpret cast of this. */
void CAnimalRanchRole::SetTableEntry(game::simulation::ObjectBase *object)
{
    reinterpret_cast<game::roles::buildings::CWorkUpBuildingRole *>(this)->SetTableEntry(object);
}

/* 0x41D0C0 (thiscall, one argument: the object; ret 4): virtual slot 6. The work-up slot 6 (0x444070) runs on this first; then
   flag190 = 1, soundSlots[0] = {active 1, mode 0}, the job 0x586090(GfxManager, kind = static_cast<unsigned>(Race()), id = candidateValue) gives the first
   job id, stored with flag190 + 1 added; the cells of the object (0x420290) get 7 in the table at 0x681E04 and 2 in 0x681CF0. */
void CAnimalRanchRole::Slot6(game::simulation::ObjectBase *object)
{
    reinterpret_cast<game::roles::buildings::CWorkUpBuildingRole *>(this)->Slot6(object);
    flag190 = 1;
    soundSlots[0].active = 1;
    soundSlots[0].mode = 0;
    const game::RaceKind kind = object->Race();
    const int id = object->type;
    const int job = S4R_GfxBuildingJobFirst(resources::CGfxManager::Current(), static_cast<int>(kind), id);
    jobs[0].job = (uint32_t)(job + flag190 + 1);
    const int cellA = static_cast<game::simulation::CBuilding *>(object)->CellOfPoint4C();
    game::map::Landscape::Get().StepFlags()[cellA] |= 7;
    const int cellB = static_cast<game::simulation::CBuilding *>(object)->CellOfPoint4C();
    game::map::Landscape::Get().CellFlags()[cellB] |= 2;
}

/* 0x41D140 (thiscall, one argument: the object; ret 4): virtual slot 3, the logic step of the ranch, by the state byte (+4, active).
   The original's EH frame (handler 0x5B2120) guards only the local CEntityEvent of the event branches; the normal path never
   destroys it, so the frame is not reproduced.
   The object's flag 0x200 (Selected) runs this->slot 22 with (obj, 1) first. Then:
   1: slot 30 (AcquireTarget, the base) on this: false gives the registration with 0x1F; true gives active = 3.
   2: flag05 above the table byte +0x1E0: flag05 = 0, active = 3, registration with 1. Else flag05 + 1 and registration with 0xE.
   3: without byte +0x1D, or without the flag 0x1000 (Working), or when AllIdsAmountAboveByte46 (0x444650) is false: registration
      with 0x1F. Otherwise by the object's type word (+0x0C):
      0x0C: when the slot 10 answer of the object at word +0x17E is 8 or more, registration with 0x1F. Else, with flag190 at 6 or
            more: flag190 - 1, job 0 = GFX(race, type) + flag190 + 1, AddAmount(1) on the object at +0x17E, registration with 0x1F.
            With flag190 below 6: the event {type 3, data1 = table byte at the entry's pointer +0x2C4} goes to the target's
            slot 20; then, when the random seed's high word is above 0x3AE1, flag190 + 1, sound entry 0 active with mode 0 and
            job 0 = GFX(race, type) + flag190 + 1. Then this's slot 18 with (obj, 1).
      0x0D: the same event to the target, then this's slot 18 with (obj, 1). Then the random seed's high word must be below
            0x4000 (else nothing more). With flag190 below 3: flag190 + 1, sound entry 0 and job 0 as above. Else the cell of the
            point at +0x4C (CellOfPoint4C) must have a clear flag bit 0 (0x681CF0) and a zero word (0x681E08): then flag190 - 1,
            the settler manager (0x72C450) adds a settler at the point with the player, kind 0x3C and count 0, and job 0 as above.
      any other type: registration with 0x1F.
   The rebuilt calls: this's slots 18 and 22, the base slot 30, the target's slot 20, the GFX job (S4R_GfxBuildingJobFirst,
   0x586090), the random step (CGameType::NextRandom, the seed at 0xA326C0 + 0x2C), CellOfPoint4C, CSettlers::AddSettler (0x4551D0,
   thiscall on 0x72C450), CPile::AddAmount (0x41A500). */
void CAnimalRanchRole::Slot3(game::simulation::ObjectBase *obj)
{
    using game::simulation::ObjectFlags;

    if (obj->HasFlag(ObjectFlags::Selected))
        CallSlot22(obj, 1);

    if (active == 1) {
        const uint8_t acquired = AcquireTarget(static_cast<game::simulation::CBuilding *>(obj));
        if (acquired == 0)
            obj->RegisterForLogicUpdate(0x1F);
        else
            active = 3;
        return;
    }

    if (active == 2) {
        if (flag05 > RanchTableEntry(this)[0x1E0]) {
            flag05 = 0;
            active = 3;
            obj->RegisterForLogicUpdate(1);
        } else {
            flag05 = static_cast<uint8_t>(flag05 + 1);
            obj->RegisterForLogicUpdate(0xE);
        }
        return;
    }

    if (active != 3)
        return;

    /* state 3 */
    if (hasTarget == 0 || !obj->HasFlag(ObjectFlags::Working)
        || !reinterpret_cast<game::roles::buildings::CWorkUpBuildingRole *>(this)->AllIdsAmountAboveByte46(obj)) {
        obj->RegisterForLogicUpdate(0x1F);
        return;
    }

    const uint16_t type = obj->type;
    if (type != 0x0C && type != 0x0D) {
        obj->RegisterForLogicUpdate(0x1F);
        return;
    }

    if (type == 0x0C) {
        /* 0x41D352: the slot 10 answer of the object at +0x17E, a full eax compared signed with 8 */
        game::simulation::ObjectBase *waiting = game::simulation::CObjectList::Instance()[
            reinterpret_cast<game::roles::buildings::CWorkUpBuildingRole *>(this)->fallbackObjectId];
        const int32_t answer = static_cast<int32_t>(waiting->CallGetHealth());
        if (answer >= game::simulation::CPile::kCapacity) {
            obj->RegisterForLogicUpdate(0x1F);
            return;
        }
        if (flag190 >= 6) {
            flag190 = static_cast<uint8_t>(flag190 - 1);
            const int job = RanchFirstJob(obj);
            jobs[0].job = static_cast<uint32_t>(job + flag190 + 1);
            static_cast<game::simulation::CPile *>(game::simulation::CObjectList::Instance()[
                reinterpret_cast<game::roles::buildings::CWorkUpBuildingRole *>(this)->fallbackObjectId])->AddAmount(1);
            obj->RegisterForLogicUpdate(0x1F);
            return;
        }
        /* the event to the target, with the table byte at the entry's pointer +0x2C4 as data1 */
        const uint8_t *table = *reinterpret_cast<const uint8_t *const *>(RanchTableEntry(this) + 0x2C4);
        game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
        game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 3, 0, 0, static_cast<int>(table[0]), 0};
        target->CallPostEvent(&event);
        const uint32_t seed = game::CGameType::Current()->NextRandom();
        if ((seed & 0xFFFF0000u) > 0x3AE10000u) {
            flag190 = static_cast<uint8_t>(flag190 + 1);
            const int job = RanchFirstJob(obj);
            soundSlots[0].active = 1;
            soundSlots[0].mode = 0;
            jobs[0].job = static_cast<uint32_t>(job + flag190 + 1);
        }
        CallSlot18(obj, 1);
        return;
    }

    /* type 0x0D (0x41D1CA) */
    {
        const uint8_t *table = *reinterpret_cast<const uint8_t *const *>(RanchTableEntry(this) + 0x2C4);
        game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[targetId];
        game::tasks::CEntityEvent event = {ENTITY_EVENT_VTBL, 3, 0, 0, static_cast<int>(table[0]), 0};
        target->CallPostEvent(&event);
        CallSlot18(obj, 1);
    }
    const uint32_t seed = game::CGameType::Current()->NextRandom();
    if ((seed & 0xFFFF0000u) >= 0x40000000u)
        return;
    if (flag190 < 3) {
        flag190 = static_cast<uint8_t>(flag190 + 1);
        const int job = RanchFirstJob(obj);
        soundSlots[0].active = 1;
        soundSlots[0].mode = 0;
        jobs[0].job = static_cast<uint32_t>(job + flag190 + 1);
        return;
    }
    /* 0x41D2BC: the cell of the point at +0x4C; its flag byte bit 0 and its word must both be clear */
    const int cell = static_cast<game::simulation::CBuilding *>(obj)->CellOfPoint4C();
    if ((game::map::Landscape::Get().CellFlags()[cell] & 1) != 0)
        return;
    if (game::map::Landscape::Get().CellWords()[cell] != 0)
        return;
    flag190 = static_cast<uint8_t>(flag190 - 1);
    const int32_t point = static_cast<game::simulation::CBuilding *>(obj)->point4C;
    game::simulation::CSettlers::Instance().AddSettler(static_cast<unsigned>(point & 0xFFFF), static_cast<unsigned>(point >> 16),
                                                       obj->Player(), 0x3C, 0);
    const int job = RanchFirstJob(obj);
    jobs[0].job = static_cast<uint32_t>(job + flag190 + 1);
}

/* 0x41D050 (thiscall, one argument: the stream; ret 4): virtual slot 1, the dump. The base dump is the original
   CWorkUpBuildingRole dump at 0x443F40, called by address; then " 1 " and " flag190 " (the byte at +0x190 as an int). */
void CAnimalRanchRole::Dump(msvc6::OStream &stream)
{
    reinterpret_cast<game::roles::buildings::CWorkUpBuildingRole *>(this)->Dump(stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (int)flag190 << (char)(' ');
}

/* 0x41CFF0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CAnimalRanchRole *CAnimalRanchRole::ScalarDeleting(unsigned flags)
{
    CAnimalRanchRole *self = this;
    self->Destruct();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(self);
    return self;
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL int S4R_CAnimalRanchRole_TypeId(game::roles::buildings::CAnimalRanchRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CAnimalRanchRole_Kind(game::roles::buildings::CAnimalRanchRole *self)
{
    auto result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x41CE30 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
   the base load; the unwind action is CWorkUpBuildingRole::DestroyBody (0x41CF40, on this). The base is the work-up role's stream
   constructor 0x443DF0 (CWorkUpBuildingRole::ConstructForLoad). Then the vtable 0x5C41C0, the version (must be 1) and flag190, which the
   original reads as a short and keeps the low byte of. */
game::roles::buildings::CAnimalRanchRole *game::roles::buildings::CAnimalRanchRole::ConstructForLoad(msvc6::IStream &stream)
{
    S4R_CWorkUpBuildingRole_ConstructForLoad(reinterpret_cast<game::roles::buildings::CWorkUpBuildingRole *>(this), &stream);
    msvc6::UnwindGuard onThrow([this] { reinterpret_cast<game::roles::buildings::CWorkUpBuildingRole *>(this)->DestroyBody(); });
    *reinterpret_cast<uintptr_t *>(this) = EXE_ADDRESS(0x005C41C0u);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    short raw = 0;
    stream >> (&raw);
    flag190 = static_cast<uint8_t>(raw);
    onThrow.Dismiss();
    return this;
}

game::roles::buildings::CAnimalRanchRole *CC_THISCALL S4R_CAnimalRanchRole_ConstructForLoad(game::roles::buildings::CAnimalRanchRole *self, void *stream)
{
    game::roles::buildings::CAnimalRanchRole *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

CC_THISCALL void S4R_CAnimalRanchRole_Dump(game::roles::buildings::CAnimalRanchRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::buildings::CAnimalRanchRole *S4R_CAnimalRanchRole_ScalarDeleting(game::roles::buildings::CAnimalRanchRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CAnimalRanchRole_Destruct(game::roles::buildings::CAnimalRanchRole *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnimalRanchRole_SetTableEntry(game::roles::buildings::CAnimalRanchRole *self, game::simulation::ObjectBase *object)
{
    self->SetTableEntry(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnimalRanchRole_Slot6(game::roles::buildings::CAnimalRanchRole *self, game::simulation::ObjectBase *object)
{
    self->Slot6(object);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CAnimalRanchRole_Slot3(game::roles::buildings::CAnimalRanchRole *self, game::simulation::ObjectBase *obj)
{
    self->Slot3(obj);
    S4R_NO_TAIL_JUMP();
}

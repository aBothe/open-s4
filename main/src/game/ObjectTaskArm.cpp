/* game/ObjectTaskArm.cpp - the task arming functions and the kind handlers (see the header). The object is CObjectList::Instance()[id] (the
   table at 0x738A4C). The original reads the fields of a null object when the table entry is missing or of the wrong kind;
   that is kept as the original's behaviour (unverified in the game, see the README rows). */
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/ObjectTaskArm.hpp"
#include "game/ObjectByteFields.hpp"
#include "game/KeyPairList.hpp"
#include "game/TaskOwnerFields.hpp"
#include "game/objects/CCart.hpp"
#include "game/CObjectList.hpp"

using game::simulation::CObjectList;

namespace {

/* the object that gets the value: the object of the id when its kind (byte +0xA) is 2 or 4, else null */
void *TaskTargetOf(void *object)
{
    if (object == nullptr)
        return nullptr;
    uint8_t kind = *(static_cast<uint8_t *>(object) + 0xA);
    return (kind == 4 || kind == 2) ? object : nullptr;
}

/* the kind-1 object of an id, else null */
void *KindOneOf(unsigned id)
{
    void *object = CObjectList::Instance()[id];
    if (object == nullptr)
        return nullptr;
    return (*(static_cast<uint8_t *>(object) + 0xA) == 1) ? object : nullptr;
}

/* the kind-8 object of an id, else null */
void *KindEightOf(unsigned id)
{
    void *object = CObjectList::Instance()[id];
    if (object == nullptr)
        return nullptr;
    return (*(static_cast<uint8_t *>(object) + 0xA) == 8) ? object : nullptr;
}

/* the task owner of the kind-1 object of an id: its dword +0x64 (the original reads it from a null object when the id is not
   kind 1: unverified, see the header) */
void *OwnerOfKindOne(unsigned id)
{
    return *reinterpret_cast<void *const *>(static_cast<uint8_t *>(KindOneOf(id)) + 0x64);
}

}

namespace game::simulation {

/* 0x43F7C0 (thiscall, the id; ret 4) */
void ArmObjectTaskA(void *self, unsigned id)
{
    uint8_t *s = static_cast<uint8_t *>(self);
    s[0x27C] = 1;
    *reinterpret_cast<uint32_t *>(s + 0x278) = id;
    SetDwordB8(TaskTargetOf(CObjectList::Instance()[id]), 4);
}

/* 0x43F810 (thiscall, the id; ret 4) */
void ArmObjectTaskB(void *self, unsigned id)
{
    uint8_t *s = static_cast<uint8_t *>(self);
    s[0x27D] = 1;
    *reinterpret_cast<uint32_t *>(s + 0x280) = id;
    SetDwordB8(TaskTargetOf(CObjectList::Instance()[id]), 3);
}

/* 0x43FEE0 (thiscall, the id; ret 4). The original calls the getter 0x468BD0 twice (for the value-2 test and, when that fails,
   for the value-1 test). The getter has no side effects and nothing writes +0xB8 in between, so one read gives the same result. */
void HandleKindOne(void *self, unsigned id)
{
    void *target = TaskTargetOf(CObjectList::Instance()[id]);
    KeyPairRemove(self, id, 1);
    uint32_t state = GetDwordB8(target);
    if (state == 2)
    {
        uint8_t *t = static_cast<uint8_t *>(target);
        if (*(t + 0xBD) != 0 && *reinterpret_cast<uint32_t *>(t + 0x120) == 2)
            --*reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 0x2B0);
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
    uint8_t *s = static_cast<uint8_t *>(self);
    s[0x288] = 1;
    *reinterpret_cast<uint32_t *>(s + 0x284) = id;
    SetOwnerValue(OwnerOfKindOne(id), 4);
}

/* 0x440240 (thiscall, the id; ret 4) */
void ArmOwnerValueB(void *self, unsigned id)
{
    uint8_t *s = static_cast<uint8_t *>(self);
    s[0x289] = 1;
    *reinterpret_cast<uint32_t *>(s + 0x28C) = id;
    SetOwnerValue(OwnerOfKindOne(id), 3);
}

/* 0x440BC0 (thiscall, the id; ret 4). The target is a CCart-layout object (SetPending138 at 0x461B80 is its method). */
void ArmPendingA(void *self, unsigned id)
{
    uint8_t *s = static_cast<uint8_t *>(self);
    s[0x294] = 1;
    *reinterpret_cast<uint32_t *>(s + 0x290) = id;
    reinterpret_cast<CCart *>(TaskTargetOf(CObjectList::Instance()[id]))->SetPending138(4);
}

/* 0x440C10 (thiscall, the id; ret 4) */
void ArmPendingB(void *self, unsigned id)
{
    uint8_t *s = static_cast<uint8_t *>(self);
    s[0x295] = 1;
    *reinterpret_cast<uint32_t *>(s + 0x298) = id;
    reinterpret_cast<CCart *>(TaskTargetOf(CObjectList::Instance()[id]))->SetPending138(3);
}

/* 0x4401A0 (thiscall, one argument; ret 4) */
uint32_t CellObjectIdOf(void *object)
{
    const uint32_t position = *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(object) + 0x4C);
    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t *cells = ::game::map::Landscape::Get().CellWords();
    const int32_t row = static_cast<int32_t>(position) >> 16;
    const int32_t column = static_cast<int32_t>(position & 0xFFFF);
    const uint32_t id = cells[width * row + column];
    if (id == 0)
        return 0;
    const uint8_t *found = reinterpret_cast<const uint8_t *>(CObjectList::Instance()[id]);
    if (found[0xA] != 1 || *reinterpret_cast<const uint16_t *>(found + 0xC) != 0x3C)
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
        const unsigned selfId = *reinterpret_cast<uint16_t *>(static_cast<uint8_t *>(self) + 6);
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
    const uint32_t pending = *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(self) + 0x290);
    if (pending != 0)
        return pending;
    const uint32_t position = *reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(object) + 0x4C);
    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t *cells = ::game::map::Landscape::Get().CellWords();
    const int32_t row = static_cast<int32_t>(position) >> 16;
    const int32_t column = static_cast<int32_t>(position & 0xFFFF);
    const uint32_t id = cells[width * row + column];
    if (id == 0)
        return 0;
    const uint8_t *found = reinterpret_cast<const uint8_t *>(CObjectList::Instance()[id]);
    if (found[0xA] != 4 || *reinterpret_cast<const uint16_t *>(found + 0xC) != 5)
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
    void *target = TaskTargetOf(CObjectList::Instance()[id]);
    KeyPairRemove(self, id, 3);
    const int32_t state = reinterpret_cast<CCart *>(target)->GetPending138();
    if (state == 2)
    {
        ArmPendingA(self, id);
    }
    else if (reinterpret_cast<CCart *>(target)->GetPending138() == 1)
    {
        ArmPendingB(self, id);
    }
}

}

CC_THISCALL uint32_t S4R_ObjectTaskArm_PendingOrCellIdFour(void *self, void *object)
{
    return game::simulation::PendingOrCellIdFour(self, object);
}

CC_THISCALL bool S4R_ObjectTaskArm_HasPendingOrCellIdFour(void *self, void *object)
{
    return game::simulation::HasPendingOrCellIdFour(self, object);
}

CC_THISCALL void S4R_ObjectTaskArm_A(void *self, unsigned id)
{
    game::simulation::ArmObjectTaskA(self, id);
}

CC_THISCALL void S4R_ObjectTaskArm_B(void *self, unsigned id)
{
    game::simulation::ArmObjectTaskB(self, id);
}

CC_THISCALL void S4R_ObjectTaskHandler_KindOne(void *self, unsigned id)
{
    game::simulation::HandleKindOne(self, id);
}

CC_THISCALL void S4R_ObjectTaskArm_OwnerA(void *self, unsigned id)
{
    game::simulation::ArmOwnerValueA(self, id);
}

CC_THISCALL void S4R_ObjectTaskArm_OwnerB(void *self, unsigned id)
{
    game::simulation::ArmOwnerValueB(self, id);
}

CC_THISCALL void S4R_ObjectTaskArm_PendingA(void *self, unsigned id)
{
    game::simulation::ArmPendingA(self, id);
}

CC_THISCALL void S4R_ObjectTaskArm_PendingB(void *self, unsigned id)
{
    game::simulation::ArmPendingB(self, id);
}

CC_THISCALL uint32_t S4R_ObjectTaskArm_CellObjectIdOf(void *unused, void *object)
{
    (void)unused;
    return game::simulation::CellObjectIdOf(object);
}

CC_THISCALL void S4R_ObjectTaskHandler_KindTwo(void *self, unsigned id)
{
    game::simulation::HandleKindTwo(self, id);
}

CC_THISCALL void S4R_ObjectTaskHandler_KindThree(void *self, unsigned id)
{
    game::simulation::HandleKindThree(self, id);
}

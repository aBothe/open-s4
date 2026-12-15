/**
 * @file CAITaskForceSquad.cpp
 * @brief CAITaskForceSquad (namespace game::ai::taskforce): the member counters by kind
 * @details
 *   slot 4 (0x5164E0): the counter of a kind 2..5, else -1; slot 6 (0x5165B0): RemoveChild, then the counter of the
 *   member's kind goes down when the member was removed; slot 7 (0x516630): ClearChildren, then the four counters are 0.
 *   slot 5 (0x516530): AddChild, then the counter of the member's kind goes up when it was linked. Slot 8 and up stay original.
 */

/* game/ai/taskforce/CAITaskForceSquad.cpp - the squad task force's counters and member removal */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"
#include "game/ai/AIObjectTable.hpp"

namespace game::ai::taskforce {

/* 0x5164E0 (thiscall, one argument, ret 4): the counter of the kind (kind 2 is +0x60), -1 for another kind */
int32_t CAITaskForceSquad::KindCount(int32_t kind)
{
    uint32_t k = static_cast<uint32_t>(kind) - AI_TF_SQUAD_KIND_FIRST;
    if (k >= AI_TF_SQUAD_KIND_COUNT)
        return -1;
    return kindCount[k];
}

/* 0x516530 (thiscall, two stack arguments, ret 8): the base add (0x5147B0); a member that was linked (3) raises
   the counter of its kind (the kind is 2..5; another kind is not counted) */
uint32_t CAITaskForceSquad::AddMember(uint8_t *member, uint32_t mode)
{
    uint32_t result = CAITaskForce::AddChild(member, mode);
    if (result == 3) {
        uint32_t kind = game::ai::ObjectKindNibble(*reinterpret_cast<const uint16_t *>(member));
        uint32_t k = kind - AI_TF_SQUAD_KIND_FIRST;
        if (k < AI_TF_SQUAD_KIND_COUNT)
            kindCount[k]++;
    }
    return result;
}

/* 0x5165B0 (thiscall, one argument, ret 4): the member leaves; its kind's counter goes down when it was removed */
uint32_t CAITaskForceSquad::RemoveMember(uint8_t *member)
{
    uint32_t result = RemoveChild(member);
    if (result == AI_TF_REMOVE_DONE) {
        uint32_t kind = game::ai::ObjectKindNibble(*reinterpret_cast<const uint16_t *>(member));
        uint32_t k = kind - AI_TF_SQUAD_KIND_FIRST;
        if (k < AI_TF_SQUAD_KIND_COUNT)
            kindCount[k]--;
    }
    return result;
}

/* 0x516630 (thiscall, ret 0): the child list is cleared, then the counters */
void CAITaskForceSquad::ClearMembers()
{
    ClearChildren();
    for (int32_t i = 0; i < AI_TF_SQUAD_KIND_COUNT; ++i)
        kindCount[i] = 0;
}

/* 0x516650 (thiscall, three stack arguments, ret 0xC): the object flags, the slot 11 call with -1, the state reset and a
   dispatch on the kind (0..10; the cases are described in the header) */
uint8_t CAITaskForceSquad::Assign(uint32_t kind, uint32_t id, uint32_t bits)
{
    using Slot11Fn = void(CC_THISCALL *)(void *, int32_t);
    SetObjectFlags(kind, id, bits);
    reinterpret_cast<Slot11Fn>(VFUNC(this, 11))(this, -1);
    byte35 = 0;
    byte36 = 0;
    SetState(1);
    byte34 = 0;
    if (kind > 10)
        return 0;
    switch (kind) {
    case 0:
        return 1;
    case 1:
        SetFlag2000();
        reinterpret_cast<Slot11Fn>(VFUNC(this, 11))(this, static_cast<int32_t>(id));
        byte35 = 0x66;
        byte36 = 0;
        SetState(2);
        return 1;
    case 2:
        SetObjectDword();
        byte35 = 1;
        byte36 = 0;
        SetState(2);
        return 1;
    case 3:
        SetFlag2000();
        if (!S4R_CAITaskForceDerived_ScanPath_515C60(this))
            return 0;
        byte35 = 0x66;
        byte36 = 6;
        SetState(2);
        return 1;
    case 4:
        SetObjectDword();
        byte35 = 3;
        byte36 = 0;
        SetState(1);
        return 1;
    case 6:
        byte35 = 0x6A;
        byte36 = 0;
        SetState(7);
        return 1;
    case 10:
        byte35 = 0x6B;
        byte36 = 0;
        SetState(2);
        return 1;
    default: /* 5, 7, 8, 9 */
        return 0;
    }
}

} /* namespace game::ai::taskforce */

uint8_t CC_THISCALL S4R_CAITaskForceSquad_Assign(game::ai::taskforce::CAITaskForceSquad *self, uint32_t kind, uint32_t id, uint32_t bits)
{
    return self->Assign(kind, id, bits);
}

int32_t CC_THISCALL S4R_CAITaskForceSquad_KindCount(game::ai::taskforce::CAITaskForceSquad *self, int32_t kind)
{
    return self->KindCount(kind);
}

uint32_t CC_THISCALL S4R_CAITaskForceSquad_AddMember(game::ai::taskforce::CAITaskForceSquad *self, uint8_t *member, uint32_t mode)
{
    return self->AddMember(member, mode);
}

uint32_t CC_THISCALL S4R_CAITaskForceSquad_RemoveMember(game::ai::taskforce::CAITaskForceSquad *self, uint8_t *member)
{
    return self->RemoveMember(member);
}

void CC_THISCALL S4R_CAITaskForceSquad_ClearMembers(game::ai::taskforce::CAITaskForceSquad *self)
{
    self->ClearMembers();
}

/**
 * @file CAITaskForceSquad.cpp
 * @brief CAITaskForceSquad (namespace game::ai::taskforce): the member counters by kind
 * @details
 *   slot 4 (0x5164E0): the counter of a kind 2..5, else -1; slot 6 (0x5165B0): RemoveChild, then the counter of the
 *   member's kind goes down when the member was removed; slot 7 (0x516630): ClearChildren, then the four counters are 0.
 *   slot 5 (0x516530): AddChild, then the counter of the member's kind goes up when it was linked. Slot 8 (0x516650, Assign)
 *   and slot 10 (0x5167F0, StepState) are rebuilt too. The state function 0x516260 and the test 0x5086A0 are not rebuilt:
 *   they are called at their addresses.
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

/* the original functions that StepState calls at their addresses (not rebuilt) */
#define FUN_00516260_State  ((void (CC_THISCALL *)(void *self))0x00516260)
#define FUN_005086A0_Member ((void (CC_CDECL *)(uint32_t memberId, uint32_t objectId))0x005086A0)

/* vtable slot 11 of a task force (thiscall, one stack argument, ret 4) */
static void CallSlot11(CAITaskForce *tf, uint32_t value)
{
    reinterpret_cast<void (CC_THISCALL *)(void *, int32_t)>(VFUNC(tf, 11))(tf, static_cast<int32_t>(value));
}

/* 0x516650 (thiscall, three stack arguments, ret 0xC): the object flags, the slot 11 call with -1, the state reset and a
   dispatch on the kind (0..10; the cases are described in the header) */
uint8_t CAITaskForceSquad::Assign(uint32_t kind, uint32_t id, uint32_t bits)
{
    SetObjectFlags(kind, id, bits);
    CallSlot11(this, 0xFFFFFFFFu);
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
        CallSlot11(this, id);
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

/* 0x5167F0 (thiscall, ret 0), vtable slot 10: the state machine by the sub-state byte35. byte34 is set to 1 first. The
   cases 1, 3 and 4 check the object (0x508360 with AI_TF_SLOT10_KIND); cases 1 and 3 pass the object's Dword4C (0x508AB0)
   to vtable slot 11 and call the state function 0x516260 on success. The cases 0x6B and 0x6C walk the child list (0x5086A0,
   and the field14 of each member through 0x508390). Every value without a case (0, 5, 7..0x6A, above 0x6C) and case 6 with
   the state reset call 0x516260 or return as the original does. */
void CAITaskForceSquad::StepState()
{
    byte34 = 1;
    switch (byte35) {
    case AI_TF_SUB_1: { /* 0x516814 */
        if (!game::ai::ObjectKindNibbleFlagged(objectId, AI_TF_SLOT10_KIND)) {
            byte35 = 0;
            byte36 = 0;
            SetState(1);
            return;
        }
        CallSlot11(this, S4R_AIObjectTable_Dword4C_508AB0(objectId));
        byte35 = AI_TF_SUB_66;
        byte36 = 2;
        FUN_00516260_State(this);
        return;
    }
    case AI_TF_SUB_2: /* 0x51684F */
        SetState(4);
        byte35 = 1;
        byte36 = 0;
        byte34 = 0x28;
        return;
    case AI_TF_SUB_3: { /* 0x516875 */
        if (!game::ai::ObjectKindNibbleFlagged(objectId, AI_TF_SLOT10_KIND)) {
            byte35 = 0;
            byte36 = 0;
            SetState(1);
            return;
        }
        CallSlot11(this, S4R_AIObjectTable_Dword4C_508AB0(objectId));
        byte35 = AI_TF_SUB_66;
        byte36 = 4;
        FUN_00516260_State(this);
        return;
    }
    case AI_TF_SUB_4: /* 0x5168CC */
        if (game::ai::ObjectKindNibbleFlagged(objectId, AI_TF_SLOT10_KIND)) {
            SetState(3);
        } else {
            byte35 = 0;
            byte36 = 0;
            SetState(1);
        }
        SetState(5);
        byte34 = 0x14;
        return;
    case AI_TF_SUB_6: /* 0x516915 */
        SetState(5);
        byte34 = 0x14;
        return;
    case AI_TF_SUB_6B: { /* 0x516932 */
        if (childHead == nullptr || static_cast<int32_t>(objectId) <= 0)
            return;
        uint8_t *member = childHead;
        while (member != nullptr) {
            FUN_005086A0_Member(*reinterpret_cast<const uint16_t *>(member), objectId);
            member = *reinterpret_cast<uint8_t *const *>(member + AI_TF_CHILD_NEXT_OFF);
        }
        byte35 = AI_TF_SUB_6C;
        byte36 = 0;
        SetState(9);
        return;
    }
    case AI_TF_SUB_6C: { /* 0x516985 */
        if (childHead == nullptr || static_cast<int32_t>(objectId) <= 0)
            return;
        bool allSet = true;
        uint8_t *member = childHead;
        while (member != nullptr) {
            if ((game::ai::ObjectField14(*reinterpret_cast<const uint16_t *>(member)) & 0x8000u) == 0)
                allSet = false;
            member = *reinterpret_cast<uint8_t *const *>(member + AI_TF_CHILD_NEXT_OFF);
        }
        if (allSet)
            SetState(8);
        return;
    }
    default: /* the state function alone */
        FUN_00516260_State(this);
        return;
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

void CC_THISCALL S4R_CAITaskForceSquad_StepState(game::ai::taskforce::CAITaskForceSquad *self)
{
    self->StepState();
}

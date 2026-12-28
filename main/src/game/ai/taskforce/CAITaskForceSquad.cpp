/**
 * @file CAITaskForceSquad.cpp
 * @brief CAITaskForceSquad (namespace game::ai::taskforce): the member counters by kind
 * @details
 *   slot 4 (0x5164E0): the counter of a kind 2..5, else -1; slot 6 (0x5165B0): RemoveChild, then the counter of the
 *   member's kind goes down when the member was removed; slot 7 (0x516630): ClearChildren, then the four counters are 0.
 *   slot 5 (0x516530): AddChild, then the counter of the member's kind goes up when it was linked. Slot 8 (0x516650, Assign)
 *   and slot 10 (0x5167F0, StepState) are rebuilt too, and the state function 0x516260 (RunSubState) that StepState calls.
 *   The test 0x5086A0 and the other functions of the state machine are not rebuilt: they are
 *   called at their addresses.
 *   The vtable is 0x5F7810. The tick is 0x5179D0 (owner not confirmed): subState not 2 calls RunSubState and returns; subState 2 routes (0x516080) unless the state is 6, then SetState(6) and stateCountdown = 0xFA.
 *   ScalarDtor (0x5164C0, vtable 0x5F7810 slot 2) runs the shared body (0x50CB70).
 */

/* game/ai/taskforce/CAITaskForceSquad.cpp - the squad task force's counters and member removal */
#include "engine/ExeImage.hpp"
#include "game/simulation/CObjectList.hpp"
#include "s4.h"
#include "game/RttiTypes.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/map/CellIndex.hpp"
#include "game/ai/taskforce/CAITaskForceShamans.hpp"

using game::simulation::ObjectFlags;

namespace game::ai::taskforce {

/* 0x515F40 (thiscall, no arguments, ret 0; returns al): InTargetSector (see the header). The stride of the map is 0x7D8948; the
   packed target is x in the low word and y in the high word. The sector of the target cell and the sector of the squad's first
   member position (FirstMemberPosition writes x then y) are compared. */
bool CAITaskForceSquad::InTargetSector()
{
    const int32_t packedTarget = target[0];
    if (packedTarget <= 0)
        return false;
    const int32_t stride = static_cast<int32_t>(game::map::CellStride());
    const int32_t targetX = packedTarget & 0xFFFF;
    const int32_t targetY = packedTarget >> 16;
    const int32_t targetSector = static_cast<int32_t>(
        game::ai::MapCellRecordLow(game::map::CellIndex(static_cast<uint32_t>(targetY * stride + targetX))));
    if (targetSector <= 0)
        return false;

    uint32_t x = 0;
    int32_t y = 0;
    if (!FirstMemberPosition(&x, &y))
        return false;
    const int32_t memberSector = static_cast<int32_t>(
        game::ai::MapCellRecordLow(game::map::CellIndex(static_cast<uint32_t>(y * stride + static_cast<int32_t>(x)))));
    return targetSector == memberSector;
}

/* 0x516480 (thiscall, three stack arguments, ret 0xC; returns this): the Squad constructor. The base constructor (0x514690)
   gets flagsA, the list index 2, the subtype and flagsB; then the vtable 0x5F7810 is stored and the four counters are cleared. */
CAITaskForceSquad *CAITaskForceSquad::Construct(uint32_t flagsA, int32_t subtypeIn, uint32_t flagsB)
{
    CAITaskForce::Construct(flagsA, 2, subtypeIn, flagsB);
    vtable = VTBL_CAITaskForceSquad;
    for (int32_t &count : kindCount)
        count = 0;
    return this;
}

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
uint32_t CAITaskForceSquad::AddMember(game::ai::taskforce::CAITaskForceMember *member, uint32_t mode)
{
    uint32_t result = CAITaskForce::AddChild(member, mode);
    if (result == 3) {
        uint32_t kind = game::ai::ObjectKindNibble(member->id);
        uint32_t k = kind - AI_TF_SQUAD_KIND_FIRST;
        if (k < AI_TF_SQUAD_KIND_COUNT)
            kindCount[k]++;
    }
    return result;
}

/* 0x5165B0 (thiscall, one argument, ret 4): the member leaves; its kind's counter goes down when it was removed */
uint32_t CAITaskForceSquad::RemoveMember(game::ai::taskforce::CAITaskForceMember *member)
{
    uint32_t result = RemoveChild(member);
    if (result == AI_TF_REMOVE_DONE) {
        uint32_t kind = game::ai::ObjectKindNibble(member->id);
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

/* the original functions that the squad's state machine calls at their addresses (not rebuilt) */

/* vtable slot 11 of a task force (thiscall, one stack argument, ret 4) */
/* 0x508960 (cdecl, one argument: the member id; ret 0; returns eax): see CAITaskForceSquad.hpp. The cast is the original's
   __RTDynamicCast call (object, 0, IEntity-side type 0x626AD8, target type 0x626D00, 0); the sub-object at +0x54 is not named. */
uint32_t CAITaskForceSquad::MemberValue(uint32_t memberId)
{
    void *const object = game::simulation::CObjectList::Instance()[memberId];
    void *const cast = msvc6::RTDynamicCast(
        object, 0, game::RttiTypes::IEntity(), game::RttiTypes::IMovingEntity(), 0);
    if (cast == nullptr)
        return 0;
    void *const sub = *reinterpret_cast<void *const *>(static_cast<uint8_t *>(cast) + 0x54);
    if (sub == nullptr)
        return 0;
    return ((uint32_t(CC_THISCALL *)(void *, uint32_t))VFUNC(sub, 13))(sub, 0u);
}

static void CallSlot11(CAITaskForce *tf, uint32_t value)
{
    tf->SetCurrent(static_cast<int32_t>(value));
}

/* 0x516650 (thiscall, three stack arguments, ret 0xC): the object flags, the slot 11 call with -1, the state reset and a
   dispatch on the kind (0..10; the cases are described in the header) */
uint8_t CAITaskForceSquad::Assign(uint32_t kind, uint32_t id, uint32_t bits)
{
    SetObjectFlags(kind, id, bits);
    CallSlot11(this, 0xFFFFFFFFu);
    subState = 0;
    resumeSubState = 0;
    SetState(1);
    stateCountdown = 0;
    if (kind > 10)
        return 0;
    switch (kind) {
    case 0:
        return 1;
    case 1:
        SetFlag2000();
        CallSlot11(this, id);
        subState = 0x66;
        resumeSubState = 0;
        SetState(2);
        return 1;
    case 2:
        SetObjectDword();
        subState = 1;
        resumeSubState = 0;
        SetState(2);
        return 1;
    case 3:
        SetFlag2000();
        if (!S4R_CAITaskForceDerived_ScanPath_515C60(this))
            return 0;
        subState = 0x66;
        resumeSubState = 6;
        SetState(2);
        return 1;
    case 4:
        SetObjectDword();
        subState = 3;
        resumeSubState = 0;
        SetState(1);
        return 1;
    case 6:
        subState = 0x6A;
        resumeSubState = 0;
        SetState(7);
        return 1;
    case 10:
        subState = 0x6B;
        resumeSubState = 0;
        SetState(2);
        return 1;
    default: /* 5, 7, 8, 9 */
        return 0;
    }
}

/* 0x516260 (thiscall, no arguments, plain ret): the state function. stateCountdown is set to 8, then the switch on subState (the
   index table at 0x516408 is read directly; values above 0x6A return). The cases (the original's order of the blocks):
   0 (0x5163CC): SetState(1). 0x64 (0x516288): subState = resumeSubState. 0x66 (0x516294): 0x516080 and 0x516250, flag 0x10000 cleared,
   stateCountdown 0x20, subState 0x65. 0x68 (0x51636A) and 0x69 (0x51639B), the same test: when field14 of the object (0x508390)
   lacks bit 0x2000000, subState = 0. 0x6A (0x5163B8): when 0x515DA0 is false, subState = 0.
   0x65 (0x5162BB) and the tail (0x5162E2..0x516311): with flag 0x10000 the limit is childCount / 2 and the threshold 0x80,
   else the limit 0 and the threshold 3. Each member whose 0x508960 value is at least the threshold adds one; the count
   reaching the limit returns at once (so with the limit 0 the first such member returns). After the walk the flag 0x10000
   is set. When target[0] equals position50, the queue is cleared (0x515C30) and subState = resumeSubState and return. Else the queue
   pops (0x515C40); when 0x515F40 is false and 0x516080 is also false, subState = resumeSubState and return; else 0x516250 and
   stateCountdown 0x20. The walk of 0x516387 (in the 0x68 case) has no effect and is not kept. */
void CAITaskForceSquad::RunSubState()
{
    stateCountdown = AI_TF_RUN_BYTE34_ENTRY;
    switch (subState) {
    case AI_TF_SUB_0:   /* 0x5163CC */
        SetState(1);
        return;
    case AI_TF_SUB_64:  /* 0x516288 */
        subState = resumeSubState;
        return;
    case AI_TF_SUB_65: { /* 0x5162BB and the tail */
        int32_t limit = 0;
        int32_t threshold = AI_TF_TAIL_THRESHOLD_NO_FLAG;
        if ((flags & AI_TF_FLAG_10000) != 0) {
            limit = childCount / 2;
            threshold = AI_TF_TAIL_THRESHOLD_FLAG;
        }
        int32_t count = 0;
        for (CAITaskForceMember *member = childHead; member != nullptr;
             member = member->next) {
            int32_t value = static_cast<int32_t>(MemberValue(member->id));
            if (value < threshold)
                continue;
            ++count;
            if (count >= limit)
                return;
        }
        flags |= AI_TF_FLAG_10000; /* stored before the compare, as the original does */
        if (target[0] == position50) {
            S4R_CAITaskForceDerived_ClearTargets_515C30(this);
            subState = resumeSubState;
            return;
        }
        S4R_CAITaskForceEx_PopTarget(this);
        if (!InTargetSector()) {
            if (!this->Route()) {
                subState = resumeSubState;
                return;
            }
        }
        CallNotSixFlag();
        stateCountdown = AI_TF_RUN_BYTE34_DONE;
        return;
    }
    case AI_TF_SUB_66:  /* 0x516294 */
        this->Route();
        CallNotSixFlag();
        flags &= ~AI_TF_FLAG_10000; /* read after the calls, as the original does */
        stateCountdown = AI_TF_RUN_BYTE34_DONE;
        subState = AI_TF_SUB_65;
        return;
    case AI_TF_SUB_68:  /* 0x51636A */
    case AI_TF_SUB_69:  /* 0x51639B: the same test */
        if (game::simulation::CObjectList::Instance()[objectId]->HasNoFlag(ObjectFlags::Bit25))
            subState = 0;
        return;
    case AI_TF_SUB_6A:  /* 0x5163B8 */
        if (!PartnerTest())
            subState = 0;
        return;
    default:
        return;
    }
}

/* 0x5167F0 (thiscall, ret 0), vtable slot 10: the state machine by the sub-state subState. stateCountdown is set to 1 first. The
   cases 1, 3 and 4 check the object (0x508360 with AI_TF_SLOT10_KIND); cases 1 and 3 pass the object's Dword4C (0x508AB0)
   to vtable slot 11 and call RunSubState on success. The cases 0x6B and 0x6C walk the child list (0x5086A0, and the field14
   of each member through 0x508390). Every value without a case (0, 5, 7..0x6A, above 0x6C) and case 6 with the state reset
   call RunSubState or return as the original does. */
void CAITaskForceSquad::StepState()
{
    stateCountdown = 1;
    switch (subState) {
    case AI_TF_SUB_1: { /* 0x516814 */
        if (!game::ai::ObjectKindNibbleFlagged(objectId, AI_TF_SLOT10_KIND)) {
            subState = 0;
            resumeSubState = 0;
            SetState(1);
            return;
        }
        CallSlot11(this, S4R_AIObjectTable_Dword4C_508AB0(objectId));
        subState = AI_TF_SUB_66;
        resumeSubState = 2;
        RunSubState();
        return;
    }
    case AI_TF_SUB_2: /* 0x51684F */
        SetState(4);
        subState = 1;
        resumeSubState = 0;
        stateCountdown = 0x28;
        return;
    case AI_TF_SUB_3: { /* 0x516875 */
        if (!game::ai::ObjectKindNibbleFlagged(objectId, AI_TF_SLOT10_KIND)) {
            subState = 0;
            resumeSubState = 0;
            SetState(1);
            return;
        }
        CallSlot11(this, S4R_AIObjectTable_Dword4C_508AB0(objectId));
        subState = AI_TF_SUB_66;
        resumeSubState = 4;
        RunSubState();
        return;
    }
    case AI_TF_SUB_4: /* 0x5168CC */
        if (game::ai::ObjectKindNibbleFlagged(objectId, AI_TF_SLOT10_KIND)) {
            SetState(3);
        } else {
            subState = 0;
            resumeSubState = 0;
            SetState(1);
        }
        SetState(5);
        stateCountdown = 0x14;
        return;
    case AI_TF_SUB_6: /* 0x516915 */
        SetState(5);
        stateCountdown = 0x14;
        return;
    case AI_TF_SUB_6B: { /* 0x516932 */
        if (childHead == nullptr || static_cast<int32_t>(objectId) <= 0)
            return;
        CAITaskForceMember *member = childHead;
        while (member != nullptr) {
            S4R_CAITaskForceShamans_SendEvent1C_5086A0(member->id, objectId);
            member = member->next;
        }
        subState = AI_TF_SUB_6C;
        resumeSubState = 0;
        SetState(9);
        return;
    }
    case AI_TF_SUB_6C: { /* 0x516985 */
        if (childHead == nullptr || static_cast<int32_t>(objectId) <= 0)
            return;
        bool allSet = true;
        CAITaskForceMember *member = childHead;
        while (member != nullptr) {
            if (game::simulation::CObjectList::Instance()[member->id]->HasNoFlag(ObjectFlags::Held))
                allSet = false;
            member = member->next;
        }
        if (allSet)
            SetState(8);
        return;
    }
    default: /* the state function alone */
        RunSubState();
        return;
    }
}

/* 0x5179D0 (thiscall, no arguments, ret 0): the tick. subState not 2: RunSubState (0x516260) and return. subState 2: when the state is
 * already AI_TF_STATE_SIX it returns; else the route (0x516080), 0x516150 with 1, SetState(6), then stateCountdown = 0xFA. */
void CAITaskForceSquad::Tick()
{
    if (subState != AI_TF_SUB_2) {
        RunSubState();
        /* not a tail call: a jump at the end would hide this slot's ret from tools/checkrets.py */
        __asm__ __volatile__("" ::: "memory");
        return;
    }
    if (state == AI_TF_STATE_SIX) {
        return;
    }
    this->Route();
    PostMemberPlacements(1u);
    SetState(AI_TF_STATE_SIX);
    stateCountdown = AI_TF_TICK_BYTE34;
}

/* 0x516150 (thiscall, one stack argument (flag), ret 4; the name is a guess; see CAITaskForceSquad.hpp). The walk of the child
 * list posts each member to the next ring cell (cyclic over the 38 offsets at 0x5F8130) whose record low value equals the start
 * cell's value; the start is target[0] (packed, must be positive). The ring index goes on from the found one. */
void CAITaskForceSquad::PostMemberPlacements(uint32_t flag)
{
    CAITaskForceMember *member = childHead;
    if (member == nullptr)
        return;
    const int32_t packed = target[0];
    if (packed <= 0)
        return;

    const uint32_t x = static_cast<uint32_t>(packed) & 0xFFFFu;
    const uint32_t y = static_cast<uint32_t>(packed) >> 16;
    const uint32_t stride = static_cast<uint32_t>(game::map::CellStride());
    const uint32_t startValue = game::ai::MapCellRecordLow(game::map::CellIndex(stride * y + x));
    const int8_t *ring = reinterpret_cast<const int8_t *>(EXE_ADDRESS(0x005F8130u));

    uint32_t k = 0;
    while (member != nullptr) {
        uint32_t cellX = 0;
        uint32_t cellY = 0;
        for (;;) {
            /* the candidate: dx at 4k, dy at 4k + 1 (signed bytes), twice the offset; both coordinates must be on the map */
            const uint32_t candX = x + 2u * static_cast<uint32_t>(static_cast<int32_t>(ring[4 * k]));
            const uint32_t candY = y + 2u * static_cast<uint32_t>(static_cast<int32_t>(ring[4 * k + 1]));
            if (candX < stride && candY < stride) {
                if (game::ai::MapCellRecordLow(game::map::CellIndex(candY * stride + candX)) == startValue) {
                    cellX = candX;
                    cellY = candY;
                    break;
                }
            }
            k = (k < 37u) ? k + 1u : 0u;
        }
        /* the found index goes on (the original advances it before the call) */
        k = (k < 37u) ? k + 1u : 0u;
        game::ai::PostPlaceEvent(static_cast<uint32_t>(member->id), cellX, cellY, flag);
        member = member->next;
    }
}

} /* namespace game::ai::taskforce */

uint8_t CC_THISCALL S4R_CAITaskForceSquad_Assign(game::ai::taskforce::CAITaskForceSquad *self, uint32_t kind, uint32_t id, uint32_t bits)
{
    return self->Assign(kind, id, bits);
}

void CC_THISCALL S4R_CAITaskForceSquad_PostMemberPlacements(game::ai::taskforce::CAITaskForceSquad *self, uint32_t flag)
{
    self->PostMemberPlacements(flag);
    /* not a tail call: keeps the ret 4 of this function visible to tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CAITaskForceSquad_KindCount(game::ai::taskforce::CAITaskForceSquad *self, int32_t kind)
{
    return self->KindCount(kind);
}

uint32_t CC_THISCALL S4R_CAITaskForceSquad_AddMember(game::ai::taskforce::CAITaskForceSquad *self, game::ai::taskforce::CAITaskForceMember *member, uint32_t mode)
{
    return self->AddMember(member, mode);
}

uint32_t CC_THISCALL S4R_CAITaskForceSquad_RemoveMember(game::ai::taskforce::CAITaskForceSquad *self, game::ai::taskforce::CAITaskForceMember *member)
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

/* 0x508960: thunk to CAITaskForceSquad::MemberValue (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CAITaskForceSquad_MemberValue(uint32_t memberId)
{
    const uint32_t value = game::ai::taskforce::CAITaskForceSquad::MemberValue(memberId);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump) */
    return value;
}

void CC_THISCALL S4R_CAITaskForceSquad_RunSubState(game::ai::taskforce::CAITaskForceSquad *self)
{
    self->RunSubState();
}

/* 0x515F40: thunk to CAITaskForceSquad::InTargetSector (thiscall, no arguments; ret 0) */
bool CC_THISCALL S4R_CAITaskForceSquad_InTargetSector(game::ai::taskforce::CAITaskForceSquad *self)
{
    const bool inside = self->InTargetSector();
    S4R_NO_TAIL_JUMP();
    return inside;
}

void CC_THISCALL S4R_CAITaskForceSquad_Tick_5179D0(game::ai::taskforce::CAITaskForceSquad *self)
{
    self->Tick();
}

namespace game::ai::taskforce {

/* 0x5164C0 (thiscall, ret 4), vtable slot 2: the shared task-force destructor body (CAITaskForceEx). */
CAITaskForce *CAITaskForceSquad::ScalarDtor(uint32_t flags) {
    return S4R_CAITaskForceEx_ScalarDtor(this, flags);
}

} /* namespace game::ai::taskforce */


/* 0x516480 */
game::ai::taskforce::CAITaskForceSquad *CC_THISCALL S4R_CAITaskForceSquad_Construct(game::ai::taskforce::CAITaskForceSquad *self, uint32_t flagsA, int32_t subtypeIn, uint32_t flagsB) {
    game::ai::taskforce::CAITaskForceSquad *r = self->Construct(flagsA, subtypeIn, flagsB);
    /* not a tail call: a jump at the end would hide this function's ret 0xC from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceSquad_ScalarDtor_5164C0(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForceSquad *obj = static_cast<game::ai::taskforce::CAITaskForceSquad *>(self);
    game::ai::taskforce::CAITaskForce *r = obj->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

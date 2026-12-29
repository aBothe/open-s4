/* game/ai/taskforce/CAITaskForceSquad.hpp - CAITaskForceSquad (vtable 0x5F7810): a task force of squad members, derived from
   CAITaskForce. Its own fields are four counters of the members by kind, at +0x60 (kind 2) to +0x6C (kind 5); the
   kind of a member is the nibble at +0x14 of its object (0x5084C0). The counters are raised by the member add (slot 5)
   and lowered when a member leaves (slot 6).
   Rebuilt here (disassembly): slot 4 (0x5164E0, KindCount), slot 6 (0x5165B0, RemoveMember) and slot 7 (0x516630,
   ClearMembers), slot 5 (0x516530, AddMember: the base add 0x5147B0, then the counter), slot 8 (0x516650, Assign) and
   slot 10 (0x5167F0, StepState: the state machine by subState), and the state function 0x516260 (RunSubState: the switch on
   subState with the shared tail).
   Not rebuilt, called at their addresses: the RTTI-style test 0x5086A0, the queue pop 0x515C40,
   the test 0x515DA0, the route 0x516080 and 0x516250. The vtable's other slots are the base's.
   Rebuilt here too: InTargetSector (0x515F40).
   Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCESQUAD_HPP
#define S4R_CAITASKFORCESQUAD_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {


/* the kinds that the counters hold: kind 2 is the first counter, kind 5 the last */
#define AI_TF_SQUAD_KIND_FIRST  2
#define AI_TF_SQUAD_KIND_COUNT  4

/* the object kind that StepState checks (0x508360 with 0xC; the meaning of the kind is not known) */
#define AI_TF_SLOT10_KIND       0xC
/* the values of subState (the sub-state) that StepState switches on (the names are by the value; the meanings are not known) */
#define AI_TF_SUB_1             0x01
#define AI_TF_SUB_2             0x02
#define AI_TF_SUB_3             0x03
#define AI_TF_SUB_4             0x04
#define AI_TF_SUB_6             0x06
#define AI_TF_SUB_66            0x66
#define AI_TF_SUB_6B            0x6B
#define AI_TF_SUB_6C            0x6C
/* the further values of subState that RunSubState (0x516260) switches on */
#define AI_TF_SUB_0             0x00
#define AI_TF_SUB_64            0x64
#define AI_TF_SUB_65            0x65
#define AI_TF_SUB_68            0x68
#define AI_TF_SUB_69            0x69
#define AI_TF_SUB_6A            0x6A
/* the state function's own constants: stateCountdown at entry and after case 0x66; the flag bit 0x10000 of the flags; the
   threshold of the tail's member count (3 without the flag, 0x80 with it); bit 0x2000000 of the object's field14 */
#define AI_TF_RUN_BYTE34_ENTRY  0x08
#define AI_TF_RUN_BYTE34_DONE   0x20
#define AI_TF_FLAG_10000        0x00010000u
#define AI_TF_TAIL_THRESHOLD_NO_FLAG 3
#define AI_TF_TAIL_THRESHOLD_FLAG    0x80
/* the state value that Tick (0x5179D0) sets when it runs the route and the sub-step (the meaning is not known) and the
   stateCountdown value it writes after that */
#define AI_TF_STATE_SIX         0x06
#define AI_TF_TICK_BYTE34       0xFA

class CAITaskForceSquad : public CAITaskForceEx {
public:
    int32_t kindCount[AI_TF_SQUAD_KIND_COUNT]; /* +0x60..+0x6C: the members by kind 2..5 */

    CAITaskForceSquad() {}

    /* 0x516480 (thiscall, three stack arguments, ret 0xC; returns this): the Squad constructor. The base constructor (0x514690)
       with the list index 2, then the four counters cleared. The vptr is set by the placement new of the factory. */
    CAITaskForceSquad *Construct(uint32_t flagsA, int32_t subtypeIn, uint32_t flagsB);

    /* slot 4 (0x5164E0, thiscall, one argument (the kind), ret 4): the counter of the kind, -1 when the kind is outside 2..5 */
    int32_t KindCount(uint32_t kind) override;
    /* slot 5 (0x516530, thiscall, two stack arguments (the member, the mode), ret 8): the base add (CAITaskForce::AddChild,
       0x5147B0); when it returns 3 (the member was linked), the counter of the member's kind goes up; returns the result */
    uint32_t AddChild(game::ai::taskforce::CAITaskForceMember *member, uint32_t mode) override;
    /* slot 6 (0x5165B0, thiscall, one argument (the member), ret 4): removes the member; when it is done, the counter of the
       member's kind goes down; returns the RemoveChild result */
    uint32_t RemoveChild(game::ai::taskforce::CAITaskForceMember *member) override;
    /* slot 7 (0x516630, thiscall, ret 0): clears the members (CAITaskForce::ClearChildren) and the four counters */
    void ClearChildren() override;
    /* slot 8 (0x516650, thiscall, three stack arguments (kind, id, bits), ret 0xC): SetObjectFlags (0x514C50); SetCurrent with -1;
       subState and resumeSubState are 0; SetState(1); stateCountdown is 0. A kind above 10 returns false. Else a case (table at 0x516798):
       0 returns true; 1 sets flag 0x2000, SetCurrent with id, subState 0x66, resumeSubState 0, SetState(2), returns true; 2 SetObjectDword,
       subState 1, resumeSubState 0, SetState(2), returns true; 3 sets flag 0x2000, returns false when the path scan (0x515C60) fails,
       else subState 0x66, resumeSubState 6, SetState(2), returns true; 4 SetObjectDword, subState 3, resumeSubState 0, SetState(1),
       returns true; 5, 7, 8, 9 return false; 6 subState 0x6A, resumeSubState 0, SetState(7), returns true; 10 subState 0x6B,
       resumeSubState 0, SetState(2), returns true. */
    bool Assign(uint32_t kind, uint32_t id, uint32_t bits) override;
    /* slot 10 (0x5167F0, thiscall, ret 0): sets stateCountdown to 1, then switches on subState. The cases 1, 3 and 4 check the
       object (0x508360 with AI_TF_SLOT10_KIND) and pass its Dword4C (0x508AB0) to SetCurrent. The cases 1 and 3 call RunSubState on
       success. The cases 0x6B and 0x6C loop over the child list (0x5086A0 and 0x508390). The other values, and 0 and the values above
       0x6C, go to RunSubState alone. */
    void StepState() override;
};

static_assert(sizeof(CAITaskForceSquad) == 0x70, "CAITaskForceSquad size");
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CAITaskForceSquad, kindCount) == 0x60, "CAITaskForceSquad::kindCount");
#pragma clang diagnostic pop

} /* namespace game::ai::taskforce */

/* hook entry points (CAITaskForceSquad.cpp) */
game::ai::taskforce::CAITaskForceSquad *CC_THISCALL S4R_CAITaskForceSquad_Construct(game::ai::taskforce::CAITaskForceSquad *self, uint32_t flagsA, int32_t subtypeIn, uint32_t flagsB); /* 0x516480 (ret 0xC) */
int32_t CC_THISCALL S4R_CAITaskForceSquad_KindCount(game::ai::taskforce::CAITaskForceSquad *self, int32_t kind);   /* 0x5164E0 (ret 4) */
uint32_t CC_THISCALL S4R_CAITaskForceSquad_AddMember(game::ai::taskforce::CAITaskForceSquad *self, game::ai::taskforce::CAITaskForceMember *member, uint32_t mode); /* 0x516530 (ret 8) */
uint32_t CC_THISCALL S4R_CAITaskForceSquad_RemoveMember(game::ai::taskforce::CAITaskForceSquad *self, game::ai::taskforce::CAITaskForceMember *member); /* 0x5165B0 (ret 4) */
void CC_THISCALL S4R_CAITaskForceSquad_ClearMembers(game::ai::taskforce::CAITaskForceSquad *self);                   /* 0x516630 (ret 0) */
uint8_t CC_THISCALL S4R_CAITaskForceSquad_Assign(game::ai::taskforce::CAITaskForceSquad *self, uint32_t kind, uint32_t id, uint32_t bits); /* 0x516650 (ret 0xC) */
void CC_THISCALL S4R_CAITaskForceSquad_StepState(game::ai::taskforce::CAITaskForceSquad *self);                         /* 0x5167F0 (ret 0) */
void CC_THISCALL S4R_CAITaskForceSquad_RunSubState(game::ai::taskforce::CAITaskForceEx *self);                          /* 0x516260 (ret 0), the Ex base's */
uint32_t CC_CDECL S4R_CAITaskForceSquad_MemberValue(uint32_t memberId);                                                /* 0x508960 (cdecl, ret 0), the Ex base's */
void CC_THISCALL S4R_CAITaskForceSquad_Tick_5179D0(game::ai::taskforce::CAITaskForceEx *self);                       /* 0x5179D0 (ret 0) */
void CC_THISCALL S4R_CAITaskForceSquad_PostMemberPlacements(game::ai::taskforce::CAITaskForceEx *self, uint32_t flag); /* 0x516150 (ret 4), the Ex base's */
void CC_THISCALL S4R_CAITaskForceSquad_CallNotSixFlag(game::ai::taskforce::CAITaskForceEx *self);                       /* 0x516250 (ret 0), the Ex base's */
bool CC_THISCALL S4R_CAITaskForceSquad_PartnerTest(game::ai::taskforce::CAITaskForceEx *self);                          /* 0x515DA0 (ret 0), the Ex base's */
bool CC_THISCALL S4R_CAITaskForceSquad_InTargetSector(game::ai::taskforce::CAITaskForceEx *self);                       /* 0x515F40 (ret 0), the Ex base's */

/* 0x5164C0 (slot 2, thiscall, one argument: the flags; ret 4): the scalar deleting destructor */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceSquad_ScalarDtor_5164C0(game::ai::taskforce::CAITaskForce *self, uint32_t flags);

#endif

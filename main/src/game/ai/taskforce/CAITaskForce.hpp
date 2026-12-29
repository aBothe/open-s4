/* game/ai/CAITaskForce.hpp - CAITaskForce (RTTI, vtable 0x5F75FC): the base of the AI task forces.
   Verified here (disassembly): the scalar deleting destructor (slot 2, 0x514700), the destructor body (0x514720, also
   called by the destructors of the derived task forces), slot 3 (0x514750: deletes this when it is not null), slot 6
   (0x5148A0: removes a member from the child list), slot 7 (0x514940: clears the child list), the partner unlink
   (0x5149B0) and the global list unlink (0x515530, cdecl).
   Rebuilt, load not verified at runtime: slots 0 and 1 (the load and save of the task force, 0x514A90 and 0x514B70).
   Slot 5 (0x5147B0, AddChild) is rebuilt too. Slot 4 (0x50CAF0) is the Reservoir's own Unused, a static member of
   CAITaskForceReservoir. Slot 10 (0x5B037A) is not rebuilt. Slots 8 (0x50CB00, returns false) and 9 (0x50CB10, returns true)
   are rebuilt. 0x514870 and 0x514910 are AddCandidate and RemoveCandidate (rebuilt). The helper 0x514A30
   (they call 0x508400, 0x508230, 0x5082E0, 0x508330 and 0x5082F0, which are not analysed yet).
   Fields: the layout comes from the code of the functions above; the derived classes add their fields after the
   base. The base is 0x50 bytes: its constructor (0x514690) writes up to +0x4C, its save (0x514B70) up to +0x4C, and the
   player AI holds base objects at a 0x50 stride. The position and the targets from +0x50 belong to CAITaskForceEx.
   The members of the child list (+0x10 head, +0x14 tail) are CAITaskForceMember records.
   Namespace game::ai. */
#ifndef S4R_CAITASKFORCE_HPP
#define S4R_CAITASKFORCE_HPP

#include "game/ai/taskforce/CAITaskForceGlobals.hpp"
#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "WrapperTrace.hpp"

namespace io::stream {
class CMemStream;
}

namespace game::ai::taskforce {

class CAITaskForceGroup;
class CAITaskForceEx;
class CAITaskForceDerived;
struct CAINearbyCounts;

#define VTBL_CAITaskForce  ((const void *)0x005F75FCu)

/* results of RemoveChild (0x5148A0): null member, member of another task force, removed */
#define AI_TF_REMOVE_NULL       0
#define AI_TF_REMOVE_NOT_OWNED  2
#define AI_TF_REMOVE_DONE       4

class CAITaskForce {
public:
    const void *vtable;              /* +0x00: VTBL_CAITaskForce; the body stores it first */
    int32_t listIndex;               /* +0x04: index of the owner's per-type list (0..8), read by CAITaskForceGroup */
    int32_t subtype;                 /* +0x08: index of the owner's subtype counter, read by CAITaskForceGroup */
    int32_t childCount;              /* +0x0C: members in the child list */
    CAITaskForceMember *childHead;   /* +0x10: first member of the child list */
    CAITaskForceMember *childTail;            /* +0x14: last member of the child list */
    CAITaskForce *globalPrev;        /* +0x18: previous task force in the global list (0x807078 head) */
    CAITaskForce *globalNext;        /* +0x1C: next task force in the global list (0x80707C tail) */
    CAITaskForce *listPrev;          /* +0x20: previous task force in the owner's per-type list */
    CAITaskForce *listNext;          /* +0x24: next task force in the owner's per-type list */
    CAITaskForceGroup *owner;        /* +0x28: the group that holds this task force (0 when none) */
    CAITaskForce *partner;           /* +0x2C: the task force linked with this one (both sides are cleared together) */
    uint8_t unknown30[4];            /* +0x30: not known */
    uint8_t stateCountdown;                  /* +0x34: cleared by the restart of the derived task forces (0x516D20) */
    uint8_t subState;                /* +0x35: the sub-state the StepState switch reads; cleared by the restart */
    uint8_t resumeSubState;          /* +0x36: the sub-state a finished wait returns to (subState = resumeSubState); cleared by the restart */
    uint8_t state;                   /* +0x37: the state; a change stamps stateStamp (0x5167D0) */
    uint32_t flags;                  /* +0x38: flag bits (0x1000 and 0x2000 are set by 0x5149D0 and 0x514A80) */
    uint32_t objectId;               /* +0x3C: an object id (its dword at +4 goes to objectDword) */
    uint32_t objectDword;            /* +0x40: the object dword read by 0x5149D0 */
    uint32_t flagsStamp;             /* +0x44: the AI clock (0x7D8950) at the last SetObjectFlags (0x514C50) */
    uint32_t stateStamp;             /* +0x48: the AI clock (0x7D8950) at the last change of state */
    uint32_t waitTime;               /* +0x4C: the game tick the Dark Tribe's gardeners (0x504F40) wait for (the time, or the time + 12 * distance) */

    /* 0x514720 (thiscall, ret 0): the destructor body: stores the vtable, unlinks the partner, removes the task force
       from its owner, clears the child list and unlinks it from the global list. The derived destructors call it. */
    void DtorBody();
    /* 0x5149C0 (thiscall, no arguments, ret 0; returns a pointer in eax): the label of the subtype, kSubtypeLabels[subtype]. The
       label names are a guess from the strings ("-", "R", "S-R", "S-MH", ...); the index is not checked, as in the original. */
    const char *SubtypeLabel() const;
    /* 0x5149B0 (thiscall, ret 0): clears the partner link on both sides. */
    void UnlinkPartner();
    /* 0x514970 (thiscall, one stack argument, ret 4): links this task force with the other one. This one's partner is cleared
       first (UnlinkPartner); a null other stops there. Else the other one's partner is cleared, and both sides point at each other. */
    void LinkPartner(CAITaskForce *other);
    /* 0x514940 (thiscall, ret 0): clears every member of the child list and the list itself. */
    void ClearChildren();
    /* 0x5148A0 (thiscall, one argument, ret 4): removes a member from the child list; returns one of the AI_TF_REMOVE_*. */
    uint32_t RemoveChild(CAITaskForceMember *member);
    /* 0x5147B0 (slot 5, thiscall, two stack arguments (the member, the mode), ret 8): links a member into the child list;
       mode 1 puts it at the front, any other mode at the back. A member already in place is kept (0x5147B0 returns 1).
       Otherwise it leaves its old owner through the owner's slot 6, then it is linked, and 3 is returned (0 for no member). */
    uint32_t AddChild(CAITaskForceMember *member, uint32_t mode);
    /* 0x514870 (thiscall, two stack arguments (the id, the mode), ret 8): the object of the id (0x508400, flag 1) is
       linked into this list through AddChild (vtable slot 5); no object: returns 0. */
    uint32_t AddCandidate(uint32_t id, uint32_t mode);
    /* 0x514910 (thiscall, one stack argument (the id), ret 4): the object of the id (0x508400, flag 0) is removed from
       this list through RemoveChild (vtable slot 6); no object: returns 2. */
    uint32_t RemoveCandidate(uint32_t id);

    /* 0x514700 (slot 2, thiscall, ret 4): the destructor body, then the object is freed when bit 0 of flags is set; returns this. */
    CAITaskForce *ScalarDtor(uint32_t flags);
    /* 0x514750 (slot 3, ret 0): frees the object through the scalar destructor (slot 2). */
    void Delete();
    /* 0x5167D0 (thiscall, ret 4): sets the state; when it changes, the time is stamped. */
    void SetState(uint32_t v);
    /* 0x514760 (thiscall, one stack argument, ret 4): the subtype becomes the argument. When it changes and the list of the new
       subtype (0x5F75C0[argument]) is this task force's list (listIndex), the owner's counters move from the old subtype to the new one. */
    void SetSubtype(int32_t newSubtype);
    /* 0x514A80 (thiscall, ret 0): sets flag bit 0x2000. */
    void SetFlag2000();
    /* 0x5149D0 (thiscall, ret 0): objectDword = the object dword of objectId; sets flag bit 0x1000. */
    void SetObjectDword();
    /* 0x514C50 (thiscall, three stack arguments, ret 0xC): flags = (flags & 0xF3FF000F) | (kind << 4) | bits; objectId = id;
       objectDword = 0; flagsStamp = the AI clock. */
    void SetObjectFlags(uint32_t kind, uint32_t id, uint32_t bits);
    /* 0x517A20 (thiscall, three stack arguments (kind, id, bits), ret 0xC; returns a bool): SetObjectFlags; vtable slot 11 with -1;
       stateCountdown, subState and resumeSubState are 0; SetState(1). Kind 0 returns true. Kind 5 calls SetFlag2000, slot 11 with id, subState 0x66,
       resumeSubState 2, SetState(2) and returns true. Any other kind returns false. */
    uint8_t AssignKind(uint32_t kind, uint32_t id, uint32_t bits);
    /* 0x517C10 (thiscall, three stack arguments (kind, id, bits), ret 0xC; returns a bool): the same prologue as AssignKind, then
       the kind (0..14, else false) goes through a table to six cases: 0 returns true; 1 (kinds 1, 7) SetFlag2000, slot 11 with id,
       subState 0x66, resumeSubState 0, SetState(2), true; 2 (kind 3) SetFlag2000, returns false when the path scan (0x515C60) fails, else
       subState 0x66, resumeSubState 0, SetState(2), true; 3 (kinds 9, 14) SetFlag2000, subState 0x70, resumeSubState 0, SetState(6), true; 4 (kind 10)
       subState 0x6B, resumeSubState 0, SetState(9), true; 5 (the other kinds) false. */
    uint8_t AssignKindTable(uint32_t kind, uint32_t id, uint32_t bits);
    /* 0x514A30 (thiscall, ret 8): the position of the first member; false (and -1, -1) without a member. */
    uint8_t FirstMemberPosition(uint32_t *xOut, int32_t *yOut);
    /* 0x5149F0 (thiscall, one stack argument: the mode, ret 4): mode 2 returns flags & 0x2000 as a bool; mode 1 returns false
       unless flags has 0x1000, then the result of ObjectFlag24Or25AndSerial(objectId, objectDword); any other mode returns false. */
    uint8_t TestFlagMode(uint32_t mode);
    /* 0x50CB00 (slot 8, ret 0xC) and 0x50CB10 (slot 9, ret 4): the base answers, false and true. */
    uint32_t Slot8(uint32_t a, uint32_t b, uint32_t c);
    uint32_t Slot9(uint32_t a);

    /* virtual dispatch (no body here: the bodies are ScalarDtor, AddChild and RemoveChild above). Each one calls the slot of
       this object's vtable, so a derived class's override runs. */
    /* vtable slot 3 (Delete, the base body 0x514750; thiscall, no arguments; ret 0). The family has this one body, so it is called directly */
    void CallDelete()
    {
        S4R_COUNT_WRAPPER(CAITaskForce_Delete);
        if (S4R_WRAPPER_VIRTUAL(CAITaskForce_Delete))
            reinterpret_cast<void (CC_THISCALL *)(void *)>(VFUNC(this, 3))(this);
        else
            Delete();
    }
    /* vtable slot 2 (the scalar deleting destructor; thiscall, one stack argument (the flags); ret 4) */
    CAITaskForce *CallScalarDtor(uint32_t flags) {
        return reinterpret_cast<CAITaskForce *(CC_THISCALL *)(void *, uint32_t)>(VFUNC(this, 2))(this, flags);
    }
    /* vtable slot 8 (Slot8, the base body 0x50CB00; thiscall, three stack arguments (a, b, c); ret 0xC; returns a bool in al) */
    uint32_t CallSlot8(uint32_t a, uint32_t b, uint32_t c) {
        return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t)>(VFUNC(this, 8))(this, a, b, c);
    }
    /* vtable slot 5 (AddChild; thiscall, two stack arguments (the member, the mode); ret 8) */
    uint32_t CallAddChild(CAITaskForceMember *member, uint32_t mode) {
        return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, CAITaskForceMember *, uint32_t)>(VFUNC(this, 5))(this, member, mode);
    }
    /* vtable slot 6 (RemoveChild; thiscall, one stack argument (the member); ret 4) */
    uint32_t CallRemoveChild(CAITaskForceMember *member) {
        return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, CAITaskForceMember *)>(VFUNC(this, 6))(this, member);
    }
    /* vtable slot 11 (SetCurrent, the hook CAITaskForceDerived::SetCurrent at 0x516130; thiscall, one stack argument (the id,
       -1 for none); ret 4). The slot first appears in the CAITaskForceEx vtable; the base task forces call it too. */
    void SetCurrent(int32_t id) {
        reinterpret_cast<void (CC_THISCALL *)(void *, int32_t)>(VFUNC(this, 11))(this, id);
    }

    /* 0x514690 (thiscall, four stack arguments, ret 0x10; returns this): the base constructor (the body is in CAITaskForce.cpp).
       The flags are flagsA | flagsB; the list index and the subtype are the two middle arguments. */
    CAITaskForce *Construct(uint32_t flagsA, int32_t listIndexIn, int32_t subtypeIn, uint32_t flagsB);

    /* the global list of all task forces (globals of the binary: head 0x807078, tail 0x80707C, count 0x807070) */
    /* 0x515060 (cdecl, a player 1..8 and a kind index; ret 0; returns eax): the factory of the player's task forces. Returns 0 when the global
       0x80727C is zero, the player is out of 1..8, the kind's table value (0x5F75C0) minus one is not 0..7, or an allocation fails.
       Kinds 0 and 3..7 allocate 0x50 or 0x60 bytes, run the constructor 0x514690 and store the vtable; kind 1 allocates 0x70 and runs 0x516480;
       kind 2 calls 0x516AE0 with the player's race (0x508F80). The SEH frame of the original is not reproduced. */
    static uint32_t CreateForPlayer(uint32_t player, uint32_t kind);
    static CAITaskForce *&GlobalHead();
    static CAITaskForce *&GlobalTail();
    static int32_t &GlobalCount();
    /* 0x807074: the phase of the step (int32; Step adds the count's remainder to it, and keeps it below 8) */
    static int32_t &StepPhase() { return CAITaskForceGlobals::Instance().stepPhase; }
    /* 0x80727C: the flag that Reset sets to 1 (uint32; its readers are not known) */
    static uint32_t &ResetFlag() { static uint32_t value{}; return value; }
    /* 0x515530 (cdecl, one argument, ret 0): unlinks a task force from the global list. */
    static void UnlinkGlobal(CAITaskForce *tf);
    /* 0x5154F0 (cdecl, one argument, ret 0): links a task force at the head of the global list; an empty list also sets the tail. */
    static void LinkGlobal(CAITaskForce *tf);
    /* 0x5154E0 (cdecl, no arguments, ret 0): the number of task forces on the global list (the count). */
    static int32_t TotalNumberOfTaskForces();
    /* 0x5155A0 (cdecl, no arguments, ret 0): debug check of the global list (walked count against TotalNumberOfTaskForces), traces only. */
    static void CheckGlobalCount();
    /* 0x515030 (cdecl, no arguments, ret 0): when the flag at 0x80727C is set, the flag is cleared and every task force of the global
       list is deleted (slot 2 with flag 1, the scalar deleting destructor) until the list is empty. */
    static void DeleteAll();
    /* 0x515010 (cdecl, no arguments, ret 0): the reset of the globals. DeleteAll runs first; then the flag at 0x80727C is 1 and the
       0x82 dwords from 0x807070 (count, step remainder, head, cursor and the table at 0x807080) are zeroed. */
    static void Reset();
    /* 0x5153F0 (cdecl, no arguments, ret 0): the step of the global list. The budget is count / 8, plus one when the remainder
       (count % 8 plus the phase at 0x807074) reaches 8. The walk starts at the cursor (0x80707C; the head when it is null) and
       visits budget task forces: byte +0x34 drops by 8 (not below 0), a zero result calls slot 10, and the walk goes on through
       +0x1C. At the end of the list the cursor goes back to the head. */
    static void Step();
    /* 0x515490 (cdecl, one argument: the id, ret 0): for an id above zero, the id's record (AttachRecord with flag 0) is taken out of
       its task force through the owner's slot 6 (RemoveChild), when the record has an owner. */
    static void RemoveOwnedById(int32_t id);
};

static_assert(offsetof(CAITaskForce, vtable) == 0x00, "CAITaskForce::vtable");
static_assert(offsetof(CAITaskForce, listIndex) == 0x04, "CAITaskForce::listIndex");
static_assert(offsetof(CAITaskForce, subtype) == 0x08, "CAITaskForce::subtype");
static_assert(offsetof(CAITaskForce, childCount) == 0x0C, "CAITaskForce::childCount");
static_assert(offsetof(CAITaskForce, childHead) == 0x10, "CAITaskForce::childHead");
static_assert(offsetof(CAITaskForce, childTail) == 0x14, "CAITaskForce::childTail");
static_assert(offsetof(CAITaskForce, globalPrev) == 0x18, "CAITaskForce::globalPrev");
static_assert(offsetof(CAITaskForce, globalNext) == 0x1C, "CAITaskForce::globalNext");
static_assert(offsetof(CAITaskForce, listPrev) == 0x20, "CAITaskForce::listPrev");
static_assert(offsetof(CAITaskForce, listNext) == 0x24, "CAITaskForce::listNext");
static_assert(offsetof(CAITaskForce, owner) == 0x28, "CAITaskForce::owner");
static_assert(offsetof(CAITaskForce, partner) == 0x2C, "CAITaskForce::partner");
static_assert(offsetof(CAITaskForce, stateCountdown) == 0x34, "CAITaskForce::stateCountdown");
static_assert(offsetof(CAITaskForce, state) == 0x37, "CAITaskForce::state");
static_assert(offsetof(CAITaskForce, flags) == 0x38, "CAITaskForce::flags");
static_assert(offsetof(CAITaskForce, objectId) == 0x3C, "CAITaskForce::objectId");
static_assert(offsetof(CAITaskForce, objectDword) == 0x40, "CAITaskForce::objectDword");
static_assert(offsetof(CAITaskForce, stateStamp) == 0x48, "CAITaskForce::stateStamp");
static_assert(offsetof(CAITaskForce, flagsStamp) == 0x44, "CAITaskForce::flagsStamp");
static_assert(offsetof(CAITaskForce, waitTime) == 0x4C, "CAITaskForce::waitTime");
static_assert(sizeof(CAITaskForce) == 0x50, "CAITaskForce size");

} /* namespace game::ai::taskforce */

/* a virtual call on a task force by slot 4 (a key; no named member yet: the base body is "Unused", Squad's is KindCount).
   The order (slot 8, CallSlot8) and the scalar destructor (slot 2, CallScalarDtor) are the members above. */
#define AI_NODE_KEY(node, arg)  ((uint32_t (CC_THISCALL *)(void *, uint32_t))VFUNC((node), 4))((node), (arg))

/* hook entry points (CAITaskForce.cpp) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForce_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x514700 (slot 2, ret 4) */
void CC_THISCALL S4R_CAITaskForce_DtorBody(game::ai::taskforce::CAITaskForce *self);                                         /* 0x514720 (ret 0) */
const char *CC_THISCALL S4R_CAITaskForce_SubtypeLabel_Sweep8(game::ai::taskforce::CAITaskForce *self);                     /* 0x5149C0 (ret 0; returns a pointer) */
void CC_THISCALL S4R_CAITaskForce_Delete(game::ai::taskforce::CAITaskForce *self);                                           /* 0x514750 (slot 3, ret 0) */
uint32_t CC_THISCALL S4R_CAITaskForce_RemoveChild(game::ai::taskforce::CAITaskForce *self, game::ai::taskforce::CAITaskForceMember *member);                 /* 0x5148A0 (slot 6, ret 4) */
uint32_t CC_THISCALL S4R_CAITaskForce_AddChild(game::ai::taskforce::CAITaskForce *self, game::ai::taskforce::CAITaskForceMember *member, uint32_t mode); /* 0x5147B0 (slot 5, ret 8) */
uint32_t CC_THISCALL S4R_CAITaskForce_AddCandidate(game::ai::taskforce::CAITaskForce *self, uint32_t id, uint32_t mode); /* 0x514870 (ret 8) */
uint32_t CC_THISCALL S4R_CAITaskForce_RemoveCandidate(game::ai::taskforce::CAITaskForce *self, uint32_t id); /* 0x514910 (ret 4) */
void CC_THISCALL S4R_CAITaskForce_ClearChildren(game::ai::taskforce::CAITaskForce *self);                                    /* 0x514940 (slot 7, ret 0) */
uint32_t CC_THISCALL S4R_CAITaskForce_Slot8(game::ai::taskforce::CAITaskForce *self, uint32_t a, uint32_t b, uint32_t c); /* 0x50CB00 (slot 8, ret 0xC): returns false */
uint32_t CC_THISCALL S4R_CAITaskForce_Slot9(game::ai::taskforce::CAITaskForce *self, uint32_t a);                                          /* 0x50CB10 (slot 9, ret 4): returns true */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceReservoir_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x50CB30 (slot 2, ret 4) */
void CC_THISCALL S4R_CAITaskForce_SetSubtype(game::ai::taskforce::CAITaskForce *self, int32_t newSubtype); /* 0x514760 (ret 4) */
void CC_THISCALL S4R_CAITaskForce_SetState37(game::ai::taskforce::CAITaskForce *self, uint32_t v);       /* 0x5167D0 (thiscall, one stack argument, ret 4) */
void CC_THISCALL S4R_CAITaskForce_SetFlag2000(game::ai::taskforce::CAITaskForce *self);                       /* 0x514A80 (thiscall, ret 0) */
void CC_THISCALL S4R_CAITaskForce_SetObjectDword40(game::ai::taskforce::CAITaskForce *self);                  /* 0x5149D0 (thiscall, ret 0) */
void CC_THISCALL S4R_CAITaskForce_SetObjectFlags(game::ai::taskforce::CAITaskForce *self, uint32_t kind, uint32_t id, uint32_t bits); /* 0x514C50 (thiscall, ret 0xC) */
uint8_t CC_THISCALL S4R_CAITaskForce_AssignKind_517A20(game::ai::taskforce::CAITaskForce *self, uint32_t kind, uint32_t id, uint32_t bits); /* 0x517A20 (thiscall, ret 0xC) */
uint8_t CC_THISCALL S4R_CAITaskForce_AssignKindTable_517C10(game::ai::taskforce::CAITaskForce *self, uint32_t kind, uint32_t id, uint32_t bits); /* 0x517C10 (thiscall, ret 0xC) */
uint8_t CC_THISCALL S4R_CAITaskForce_FirstMemberPosition(game::ai::taskforce::CAITaskForce *self, uint32_t *xOut, int32_t *yOut); /* 0x514A30 (thiscall, two stack arguments, ret 8) */
uint8_t CC_THISCALL S4R_CAITaskForce_TestFlagMode(game::ai::taskforce::CAITaskForce *self, uint32_t mode); /* 0x5149F0 (thiscall, one stack argument, ret 4) */
void CC_THISCALL S4R_CAITaskForceReservoir_Slot10(game::ai::taskforce::CAITaskForce *self);                                         /* 0x50CB20 (slot 10, ret 0) */
uint8_t CC_THISCALL S4R_CAITaskForceDerived_Slot8(game::ai::taskforce::CAITaskForceDerived *self, uint32_t kind, uint32_t b, uint32_t c); /* 0x516D20 (slot 8, ret 0xC) */
void CC_THISCALL S4R_CAITaskForce_UnlinkPartner(game::ai::taskforce::CAITaskForce *self);                                    /* 0x5149B0 (ret 0) */
void CC_THISCALL S4R_CAITaskForce_LinkPartner(game::ai::taskforce::CAITaskForce *self, game::ai::taskforce::CAITaskForce *other); /* 0x514970 (thiscall, one stack argument, ret 4) */
void CC_CDECL S4R_CAITaskForce_UnlinkGlobal(game::ai::taskforce::CAITaskForce *tf);                                          /* 0x515530 (cdecl, ret 0) */
uint32_t CC_CDECL S4R_CAITaskForce_CreateForPlayer515060(uint32_t player, uint32_t kind); /* 0x515060 */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForce_Construct(game::ai::taskforce::CAITaskForce *self, uint32_t flagsA, int32_t listIndexIn, int32_t subtypeIn, uint32_t flagsB); /* 0x514690 (ret 0x10) */
void CC_CDECL S4R_CAITaskForce_LinkGlobal(game::ai::taskforce::CAITaskForce *tf);                                            /* 0x5154F0 (cdecl, ret 0) */
int32_t CC_CDECL S4R_CAITaskForce_TotalNumberOfTaskForces();                                                                 /* 0x5154E0 (cdecl, ret 0) */
void CC_CDECL S4R_CAITaskForce_CheckGlobalCount();                                                                           /* 0x5155A0 (cdecl, ret 0) */
void CC_CDECL S4R_CAITaskForce_DeleteAll();                                                                                  /* 0x515030 (cdecl, ret 0) */
void CC_CDECL S4R_CAITaskForce_RemoveOwnedById(int32_t id);                                                                  /* 0x515490 (cdecl, ret 0) */
void CC_CDECL S4R_CAITaskForce_Reset_515010();                                                                               /* 0x515010 (cdecl, ret 0) */
void CC_CDECL S4R_CAITaskForce_Step_5153F0();                                                                                /* 0x5153F0 (cdecl, ret 0) */
/* the persistence of CAITaskForceEx, shared by the eleven derived task force vtables */
void CC_STDCALL S4R_TaskForceFields_Load(game::ai::taskforce::CAITaskForceEx *self, io::stream::CMemStream &stream);                                               /* 0x515B70 (slot 0, ret 8) */
void CC_STDCALL S4R_CAITaskForceBase_Load(game::ai::taskforce::CAITaskForce *self, io::stream::CMemStream &stream);                                                            /* 0x514A90 (slot 0, ret 8) */
void CC_STDCALL S4R_CAITaskForceBase_Save(game::ai::taskforce::CAITaskForce *self, io::stream::CMemStream &stream);                                                            /* 0x514B70 (slot 1, ret 8) */
void CC_STDCALL S4R_TaskForceFields_Save(game::ai::taskforce::CAITaskForceEx *self, io::stream::CMemStream &stream);                                               /* 0x515BD0 (slot 1, ret 8) */

void CC_THISCALL S4R_CAITaskForceDerived_ClearTargets_515C30(game::ai::taskforce::CAITaskForceEx *self); /* 0x515C30 (thiscall, no arguments, plain ret) */
void CC_THISCALL S4R_CAITaskForceDerived_PostFlagAtTarget_517720(game::ai::taskforce::CAITaskForceEx *self, uint32_t flag); /* 0x517720 (thiscall, one stack argument, ret 4) */
uint32_t CC_THISCALL S4R_CAITaskForceDerived_HeadCell_5177A0(game::ai::taskforce::CAITaskForceEx *self); /* 0x5177A0 (thiscall, no arguments, plain ret) */
void CC_THISCALL S4R_CAITaskForceDerived_SubStep_5177D0(game::ai::taskforce::CAITaskForceEx *self); /* 0x5177D0 (thiscall, no arguments, plain ret) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_Route_517750(game::ai::taskforce::CAITaskForceEx *self, int32_t targetId); /* 0x517750 (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CAITaskForceDerived_ResolveTarget_515FD0(game::ai::taskforce::CAITaskForceEx *self); /* 0x515FD0 (thiscall, plain ret, bool) */
bool CC_THISCALL S4R_CAITaskForceDerived_SetCurrent_516130(game::ai::taskforce::CAITaskForceEx *self, int32_t value); /* 0x516130 (slot 11, thiscall, ret 4, returns true) */
bool CC_THISCALL S4R_CAITaskForceDerived_ScanPath_515C60(game::ai::taskforce::CAITaskForceEx *self);      /* 0x515C60 (thiscall, plain ret, bool) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_KindSearch_517120(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg); /* 0x517120 (thiscall, ret 0x10) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_NearestObject_517650(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg); /* 0x517650 (thiscall, ret 0x10) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_RandomSpot_517490(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg); /* 0x517490 (thiscall, ret 0x10) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_TypeSearch_5172B0(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg); /* 0x5172B0 (thiscall, ret 0x10) */
int32_t CC_CDECL S4R_AIWeightedPick_5170A0(const int32_t *values, const int32_t *weights, int32_t count); /* 0x5170A0 (cdecl, plain ret) */
int32_t CC_CDECL S4R_CAITaskForceDerived_PickFromFour_517000(int32_t idx0, int32_t w0, int32_t idx1, int32_t w1, int32_t idx2, int32_t w2, int32_t w3, uint32_t mask); /* 0x517000 (cdecl, plain ret) */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_5171B0(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags); /* 0x5171B0 (stdcall, ret 8; slot 12) */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_516F40(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags); /* 0x516F40 (stdcall, ret 8; slot 12) */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_517380(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags); /* 0x517380 (stdcall, ret 8) */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_517580(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags); /* 0x517580 (stdcall, ret 8) */
#endif

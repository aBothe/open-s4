/* game/ai/taskforce/CAITaskForce.hpp - CAITaskForce: the base of the AI task forces (was RTTI, vtable 0x5F75FC).
   Virtual slots, declared in the order of the original vtable:
     0 Load (0x514A90), 1 Save (0x514B70), 2 the destructor (0x514700), 3 Delete (0x514750), 4 KindCount (0x50CAF0, returns -1),
     5 AddChild (0x5147B0), 6 RemoveChild (0x5148A0), 7 ClearChildren (0x514940), 8 Assign (0x50CB00, returns false),
     9 IsAddEntityOk (0x50CB10, returns true), 10 StepState (pure here); CAITaskForceEx adds 11 SetCurrent.
   The derived classes override slots as the original vtables did; their fields come after the base's 0x50 bytes.
   Namespace game::ai::taskforce. */
#ifndef S4R_CAITASKFORCE_HPP
#define S4R_CAITASKFORCE_HPP

#include "game/ai/taskforce/CAITaskForceGlobals.hpp"
#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceMember.hpp"

namespace io::stream {
class CMemStream;
}

namespace game::ai::taskforce {

class CAITaskForceGroup;
class CAITaskForceEx;
class CAITaskForceDerived;
struct CAINearbyCounts;

/* results of RemoveChild (0x5148A0): null member, member of another task force, removed */
#define AI_TF_REMOVE_NULL       0
#define AI_TF_REMOVE_NOT_OWNED  2
#define AI_TF_REMOVE_DONE       4

class CAITaskForce {
public:
    int32_t listIndex;               /* +0x04: index of the owner's per-type list (0..8), read by CAITaskForceGroup */
    int32_t subtype;                 /* +0x08: index of the owner's subtype counter, read by CAITaskForceGroup */
    int32_t childCount;              /* +0x0C: members in the child list */
    CAITaskForceMember *childHead;   /* +0x10: first member of the child list */
    CAITaskForceMember *childTail;   /* +0x14: last member of the child list */
    CAITaskForce *globalPrev;        /* +0x18: previous task force in the global list (0x807078 head) */
    CAITaskForce *globalNext;        /* +0x1C: next task force in the global list (0x80707C tail) */
    CAITaskForce *listPrev;          /* +0x20: previous task force in the owner's per-type list */
    CAITaskForce *listNext;          /* +0x24: next task force in the owner's per-type list */
    CAITaskForceGroup *owner;        /* +0x28: the group that holds this task force (0 when none) */
    CAITaskForce *partner;           /* +0x2C: the task force linked with this one (both sides are cleared together) */
    uint32_t saveIndex;              /* +0x30: the number CAITaskForceGroup::Save gives each task force, for the partner index */
    uint8_t stateCountdown;          /* +0x34: cleared by the restart of the derived task forces (0x516D20) */
    uint8_t subState;                /* +0x35: the sub-state the StepState switch reads; cleared by the restart */
    uint8_t resumeSubState;          /* +0x36: the sub-state a finished wait returns to; cleared by the restart */
    uint8_t state;                   /* +0x37: the state; a change stamps stateStamp (0x5167D0) */
    uint32_t flags;                  /* +0x38: flag bits (0x1000 and 0x2000 are set by 0x5149D0 and 0x514A80) */
    uint32_t objectId;               /* +0x3C: an object id (its dword at +4 goes to objectDword) */
    uint32_t objectDword;            /* +0x40: the object dword read by 0x5149D0 */
    uint32_t flagsStamp;             /* +0x44: the AI clock (0x7D8950) at the last SetObjectFlags (0x514C50) */
    uint32_t stateStamp;             /* +0x48: the AI clock (0x7D8950) at the last change of state */
    uint32_t waitTime;               /* +0x4C: the game tick the Dark Tribe's gardeners (0x504F40) wait for */

    /* the constructor takes no action: the placement new of a concrete class sets its vptr, and Construct sets the fields */
    CAITaskForce() {}

    /* the virtuals are declared in the original's slot order (the destructor is slot 2): do not reorder */
    /* slot 0 (0x514A90, stdcall in the original: the object, the stream; ret 8): the load of the base fields, tags 0xA59E0100..0103 */
    virtual void Load(io::stream::CMemStream &stream);
    /* slot 1 (0x514B70, ret 8): the save of the base fields */
    virtual void Save(io::stream::CMemStream &stream);
    /* slot 2 (0x514700): the destructor runs DtorBody; the deleting variant is ScalarDtor (game_delete when bit 0 is set) */
    virtual ~CAITaskForce();
    /* slot 3 (0x514750): frees the object through the destructor */
    virtual void Delete();
    /* slot 4 (0x50CAF0): the key of a node; the base answers -1 (the Reservoir's Unused). Squad answers its kind count. */
    virtual int32_t KindCount(uint32_t kind);
    /* slot 5 (0x5147B0, thiscall, two stack arguments (the member, the mode), ret 8): links a member into the child list;
       mode 1 puts it at the front, any other mode at the back. A member already in place is kept (returns 1).
       Otherwise it leaves its old owner through RemoveChild, then it is linked, and 3 is returned (0 for no member). */
    virtual uint32_t AddChild(CAITaskForceMember *member, uint32_t mode);
    /* slot 6 (0x5148A0, one argument, ret 4): removes a member from the child list; returns one of the AI_TF_REMOVE_* */
    virtual uint32_t RemoveChild(CAITaskForceMember *member);
    /* slot 7 (0x514940): clears every member of the child list and the list itself */
    virtual void ClearChildren();
    /* slot 8 (0x50CB00 in the base, ret 0xC): assigns a kind to an id; the base answers false. The derived classes assign. */
    virtual bool Assign(uint32_t kind, uint32_t id, uint32_t bits);
    /* slot 9 (0x50CB10 in the base, one argument, ret 4): whether an entity may join; the base answers true */
    virtual bool IsAddEntityOk(uint32_t entity);
    /* slot 10: the state step of the class (the original's pure slot in the base; every concrete class overrides it) */
    virtual void StepState() = 0;

    /* 0x514720 (thiscall, ret 0): the destructor body: unlinks the partner, removes the task force from its owner, clears the
       child list and unlinks it from the global list. The qualified calls are kept on purpose: the body runs while the vptr
       may still be the derived one, and the original calls the base members here. */
    void DtorBody();
    /* 0x514700 (slot 2 in the original): the destructor body, then the object is freed when bit 0 of flags is set; returns this */
    CAITaskForce *ScalarDtor(uint32_t flags);
    /* 0x5149C0 (thiscall, no arguments, ret 0; returns a pointer in eax): the label of the subtype, kSubtypeLabels[subtype] */
    const char *SubtypeLabel() const;
    /* 0x5149B0 (thiscall, ret 0): clears the partner link on both sides. */
    void UnlinkPartner();
    /* 0x514970 (thiscall, one stack argument, ret 4): links this task force with the other one */
    void LinkPartner(CAITaskForce *other);
    /* 0x514870 (thiscall, two stack arguments (the id, the mode), ret 8): the object of the id is linked through AddChild; no object: 0 */
    uint32_t AddCandidate(uint32_t id, uint32_t mode);
    /* 0x514910 (thiscall, one stack argument (the id), ret 4): the object of the id is removed through RemoveChild; no object: 2 */
    uint32_t RemoveCandidate(uint32_t id);
    /* 0x5167D0 (thiscall, ret 4): sets the state; when it changes, the time is stamped. */
    void SetState(uint32_t v);
    /* 0x514760 (thiscall, one stack argument, ret 4): the subtype becomes the argument; the owner's counters move when needed */
    void SetSubtype(int32_t newSubtype);
    /* 0x514A80 (thiscall, ret 0): sets flag bit 0x2000. */
    void SetFlag2000();
    /* 0x5149D0 (thiscall, ret 0): objectDword = the object dword of objectId; sets flag bit 0x1000. */
    void SetObjectDword();
    /* 0x514C50 (thiscall, three stack arguments, ret 0xC): flags = (flags & 0xF3FF000F) | (kind << 4) | bits; objectId = id;
       objectDword = 0; flagsStamp = the AI clock. */
    void SetObjectFlags(uint32_t kind, uint32_t id, uint32_t bits);
    /* 0x514A30 (thiscall, ret 8): the position of the first member; false (and -1, -1) without a member. */
    uint8_t FirstMemberPosition(uint32_t *xOut, int32_t *yOut);
    /* 0x5149F0 (thiscall, one stack argument: the mode, ret 4): see the .cpp for the modes */
    uint8_t TestFlagMode(uint32_t mode);

    /* 0x514690 (thiscall, four stack arguments, ret 0x10; returns this): the base constructor. The flags are flagsA | flagsB;
       the list index and the subtype are the two middle arguments. Links the task force on the global list. */
    CAITaskForce *Construct(uint32_t flagsA, int32_t listIndexIn, int32_t subtypeIn, uint32_t flagsB);

    /* wrappers kept for the callers of the original (each one is a plain virtual call, or the non-virtual body where all
       classes share it) */
    void CallDelete() { Delete(); }
    CAITaskForce *CallScalarDtor(uint32_t flags) { return ScalarDtor(flags); }
    bool CallSlot8(uint32_t a, uint32_t b, uint32_t c) { return Assign(a, b, c); }
    uint32_t CallAddChild(CAITaskForceMember *member, uint32_t mode) { return AddChild(member, mode); }
    uint32_t CallRemoveChild(CAITaskForceMember *member) { return RemoveChild(member); }

    /* the global list of all task forces (globals of the binary: head 0x807078, tail 0x80707C, count 0x807070) */
    /* 0x515060 (cdecl, a player 1..8 and a kind index; ret 0; returns eax): the factory of the player's task forces */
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
    /* 0x5154F0 (cdecl, one argument, ret 0): links a task force at the head of the global list */
    static void LinkGlobal(CAITaskForce *tf);
    /* 0x5154E0 (cdecl, no arguments, ret 0): the number of task forces on the global list (the count). */
    static int32_t TotalNumberOfTaskForces();
    /* 0x5155A0 (cdecl, no arguments, ret 0): debug check of the global list, traces only. */
    static void CheckGlobalCount();
    /* 0x515030 (cdecl, no arguments, ret 0): deletes every task force of the global list when the flag at 0x80727C is set */
    static void DeleteAll();
    /* 0x515010 (cdecl, no arguments, ret 0): the reset of the globals */
    static void Reset();
    /* 0x5153F0 (cdecl, no arguments, ret 0): the step of the global list (see the .cpp) */
    static void Step();
    /* 0x515490 (cdecl, one argument: the id, ret 0): removes the id's record from its owner's task force */
    static void RemoveOwnedById(int32_t id);
};

/* CAITaskForce is polymorphic (the vptr is the first dword), so offsetof is used on purpose here */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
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
static_assert(offsetof(CAITaskForce, saveIndex) == 0x30, "CAITaskForce::saveIndex");
static_assert(offsetof(CAITaskForce, stateCountdown) == 0x34, "CAITaskForce::stateCountdown");
static_assert(offsetof(CAITaskForce, state) == 0x37, "CAITaskForce::state");
static_assert(offsetof(CAITaskForce, flags) == 0x38, "CAITaskForce::flags");
static_assert(offsetof(CAITaskForce, objectId) == 0x3C, "CAITaskForce::objectId");
static_assert(offsetof(CAITaskForce, objectDword) == 0x40, "CAITaskForce::objectDword");
static_assert(offsetof(CAITaskForce, flagsStamp) == 0x44, "CAITaskForce::flagsStamp");
static_assert(offsetof(CAITaskForce, stateStamp) == 0x48, "CAITaskForce::stateStamp");
static_assert(offsetof(CAITaskForce, waitTime) == 0x4C, "CAITaskForce::waitTime");
#pragma clang diagnostic pop
static_assert(sizeof(CAITaskForce) == 0x50, "CAITaskForce size");

} /* namespace game::ai::taskforce */

/* a virtual call on a task force by slot 4 (KindCount): the node is a task force of any class */
#define AI_NODE_KEY(node, arg)  (static_cast<game::ai::taskforce::CAITaskForce *>(node)->KindCount(arg))

/* hook entry points (CAITaskForce.cpp). The thiscall ones call the members qualified. */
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
uint8_t CC_THISCALL S4R_CAITaskForce_FirstMemberPosition(game::ai::taskforce::CAITaskForce *self, uint32_t *xOut, int32_t *yOut); /* 0x514A30 (thiscall, two stack arguments, ret 8) */
uint8_t CC_THISCALL S4R_CAITaskForce_TestFlagMode(game::ai::taskforce::CAITaskForce *self, uint32_t mode); /* 0x5149F0 (thiscall, one stack argument, ret 4) */
                                        /* 0x50CB20 (slot 10, ret 0) */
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
/* the base load and save (slots 0 and 1; stdcall in the original: the object, the stream) */
void CC_STDCALL S4R_CAITaskForceBase_Load(game::ai::taskforce::CAITaskForce *self, io::stream::CMemStream &stream);                                                            /* 0x514A90 (slot 0, ret 8) */
void CC_STDCALL S4R_CAITaskForceBase_Save(game::ai::taskforce::CAITaskForce *self, io::stream::CMemStream &stream);                                                            /* 0x514B70 (slot 1, ret 8) */

#endif

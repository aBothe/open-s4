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
   base. The base is 0x54 bytes: position50 at +0x50 is its last field (the save function writes up to +0x4C).
   Member nodes of the child list (+0x10 head, +0x14 tail) have no class of their own yet, so they are raw
   pointers: a member node has owner at +0x08, the previous member at +0x0C and the next one at +0x10.
   Namespace game::ai. */
#ifndef S4R_CAITASKFORCE_HPP
#define S4R_CAITASKFORCE_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai::taskforce {

class CAITaskForceGroup;

#define VTBL_CAITaskForce  ((const void *)0x005F75FC)

/* the child list of a task force holds members; their links are raw (see above) */
#define AI_TF_CHILD_OWNER_OFF   0x08
#define AI_TF_CHILD_PREV_OFF    0x0C
#define AI_TF_CHILD_NEXT_OFF    0x10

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
    uint8_t *childHead;              /* +0x10: first member of the child list (raw, see above) */
    uint8_t *childTail;              /* +0x14: last member of the child list */
    CAITaskForce *globalPrev;        /* +0x18: previous task force in the global list (0x807078 head) */
    CAITaskForce *globalNext;        /* +0x1C: next task force in the global list (0x80707C tail) */
    CAITaskForce *listPrev;          /* +0x20: previous task force in the owner's per-type list */
    CAITaskForce *listNext;          /* +0x24: next task force in the owner's per-type list */
    CAITaskForceGroup *owner;        /* +0x28: the group that holds this task force (0 when none) */
    CAITaskForce *partner;           /* +0x2C: the task force linked with this one (both sides are cleared together) */
    uint8_t unknown30[4];            /* +0x30: not known */
    uint8_t byte34;                  /* +0x34: cleared by the restart of the derived task forces (0x516D20) */
    uint8_t byte35;                  /* +0x35: a counter or sub-state (names are guesses), cleared by the restart */
    uint8_t byte36;                  /* +0x36: cleared by the restart */
    uint8_t state;                   /* +0x37: the state; a change stamps stateStamp (0x5167D0) */
    uint32_t flags;                  /* +0x38: flag bits (0x1000 and 0x2000 are set by 0x5149D0 and 0x514A80) */
    uint32_t objectId;               /* +0x3C: an object id (its dword at +4 goes to objectDword) */
    uint32_t objectDword;            /* +0x40: the object dword read by 0x5149D0 */
    uint32_t flagsStamp;             /* +0x44: the AI clock (0x7D8950) at the last SetObjectFlags (0x514C50) */
    uint32_t stateStamp;             /* +0x48: the AI clock (0x7D8950) at the last change of state */
    uint8_t unknown4C[4];            /* +0x4C: not known */
    int32_t position50;              /* +0x50: the current position, packed (x << 16 | y); SetCurrent (0x516130) stores it; the derived, squad and manakopter families read it */

    /* 0x514720 (thiscall, ret 0): the destructor body: stores the vtable, unlinks the partner, removes the task force
       from its owner, clears the child list and unlinks it from the global list. The derived destructors call it. */
    void DtorBody();
    /* 0x5149B0 (thiscall, ret 0): clears the partner link on both sides. */
    void UnlinkPartner();
    /* 0x514940 (thiscall, ret 0): clears every member of the child list and the list itself. */
    void ClearChildren();
    /* 0x5148A0 (thiscall, one argument, ret 4): removes a member from the child list; returns one of the AI_TF_REMOVE_*. */
    uint32_t RemoveChild(uint8_t *member);
    /* 0x5147B0 (slot 5, thiscall, two stack arguments (the member, the mode), ret 8): links a member into the child list;
       mode 1 puts it at the front, any other mode at the back. A member already in place is kept (0x5147B0 returns 1).
       Otherwise it leaves its old owner through the owner's slot 6, then it is linked, and 3 is returned (0 for no member). */
    uint32_t AddChild(uint8_t *member, uint32_t mode);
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
    /* 0x514A80 (thiscall, ret 0): sets flag bit 0x2000. */
    void SetFlag2000();
    /* 0x5149D0 (thiscall, ret 0): objectDword = the object dword of objectId; sets flag bit 0x1000. */
    void SetObjectDword();
    /* 0x514C50 (thiscall, three stack arguments, ret 0xC): flags = (flags & 0xF3FF000F) | (kind << 4) | bits; objectId = id;
       objectDword = 0; flagsStamp = the AI clock. */
    void SetObjectFlags(uint32_t kind, uint32_t id, uint32_t bits);
    /* 0x517A20 (thiscall, three stack arguments (kind, id, bits), ret 0xC; returns a bool): SetObjectFlags; vtable slot 11 with -1;
       byte34, byte35 and byte36 are 0; SetState(1). Kind 0 returns true. Kind 5 calls SetFlag2000, slot 11 with id, byte35 0x66,
       byte36 2, SetState(2) and returns true. Any other kind returns false. */
    uint8_t AssignKind(uint32_t kind, uint32_t id, uint32_t bits);
    /* 0x517C10 (thiscall, three stack arguments (kind, id, bits), ret 0xC; returns a bool): the same prologue as AssignKind, then
       the kind (0..14, else false) goes through a table to six cases: 0 returns true; 1 (kinds 1, 7) SetFlag2000, slot 11 with id,
       byte35 0x66, byte36 0, SetState(2), true; 2 (kind 3) SetFlag2000, returns false when the path scan (0x515C60) fails, else
       byte35 0x66, byte36 0, SetState(2), true; 3 (kinds 9, 14) SetFlag2000, byte35 0x70, byte36 0, SetState(6), true; 4 (kind 10)
       byte35 0x6B, byte36 0, SetState(9), true; 5 (the other kinds) false. */
    uint8_t AssignKindTable(uint32_t kind, uint32_t id, uint32_t bits);
    /* 0x514A30 (thiscall, ret 8): the position of the first member; false (and -1, -1) without a member. */
    uint8_t FirstMemberPosition(uint32_t *xOut, int32_t *yOut);
    /* 0x50CB00 (slot 8, ret 0xC) and 0x50CB10 (slot 9, ret 4): the base answers, false and true. */
    uint32_t Slot8(uint32_t a, uint32_t b, uint32_t c);
    uint32_t Slot9(uint32_t a);

    /* the global list of all task forces (globals of the binary: head 0x807078, tail 0x80707C, count 0x807070) */
    static CAITaskForce *&GlobalHead();
    static CAITaskForce *&GlobalTail();
    static int32_t &GlobalCount();
    /* 0x515530 (cdecl, one argument, ret 0): unlinks a task force from the global list. */
    static void UnlinkGlobal(CAITaskForce *tf);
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
static_assert(offsetof(CAITaskForce, byte34) == 0x34, "CAITaskForce::byte34");
static_assert(offsetof(CAITaskForce, state) == 0x37, "CAITaskForce::state");
static_assert(offsetof(CAITaskForce, flags) == 0x38, "CAITaskForce::flags");
static_assert(offsetof(CAITaskForce, objectId) == 0x3C, "CAITaskForce::objectId");
static_assert(offsetof(CAITaskForce, objectDword) == 0x40, "CAITaskForce::objectDword");
static_assert(offsetof(CAITaskForce, stateStamp) == 0x48, "CAITaskForce::stateStamp");
static_assert(offsetof(CAITaskForce, unknown4C) == 0x4C, "CAITaskForce::unknown4C");
static_assert(offsetof(CAITaskForce, position50) == 0x50, "CAITaskForce::position50");

} /* namespace game::ai::taskforce */

/* hook entry points (CAITaskForce.cpp) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForce_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x514700 (slot 2, ret 4) */
void CC_THISCALL S4R_CAITaskForce_DtorBody(game::ai::taskforce::CAITaskForce *self);                                         /* 0x514720 (ret 0) */
void CC_THISCALL S4R_CAITaskForce_Delete(game::ai::taskforce::CAITaskForce *self);                                           /* 0x514750 (slot 3, ret 0) */
uint32_t CC_THISCALL S4R_CAITaskForce_RemoveChild(game::ai::taskforce::CAITaskForce *self, uint8_t *member);                 /* 0x5148A0 (slot 6, ret 4) */
uint32_t CC_THISCALL S4R_CAITaskForce_AddChild(game::ai::taskforce::CAITaskForce *self, uint8_t *member, uint32_t mode); /* 0x5147B0 (slot 5, ret 8) */
uint32_t CC_THISCALL S4R_CAITaskForce_AddCandidate(game::ai::taskforce::CAITaskForce *self, uint32_t id, uint32_t mode); /* 0x514870 (ret 8) */
uint32_t CC_THISCALL S4R_CAITaskForce_RemoveCandidate(game::ai::taskforce::CAITaskForce *self, uint32_t id); /* 0x514910 (ret 4) */
void CC_THISCALL S4R_CAITaskForce_ClearChildren(game::ai::taskforce::CAITaskForce *self);                                    /* 0x514940 (slot 7, ret 0) */
uint32_t CC_THISCALL S4R_CAITaskForce_Slot8(game::ai::taskforce::CAITaskForce *self, uint32_t a, uint32_t b, uint32_t c); /* 0x50CB00 (slot 8, ret 0xC): returns false */
uint32_t CC_THISCALL S4R_CAITaskForce_Slot9(game::ai::taskforce::CAITaskForce *self, uint32_t a);                                          /* 0x50CB10 (slot 9, ret 4): returns true */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceReservoir_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x50CB30 (slot 2, ret 4) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceEx_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags);        /* 0x50CB70 (slot 2, ret 4) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceDarkGardeners_ScalarDtor_515360(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x515360 (slot 2, ret 4, vtable 0x5F76A0) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceShamans_ScalarDtor_515390(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x515390 (slot 2, ret 4, vtable 0x5F766C) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceManakopters_ScalarDtor_5153C0(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x5153C0 (slot 2, ret 4, vtable 0x5F7638) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceSquad_ScalarDtor_5164C0(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x5164C0 (slot 2, ret 4, vtable 0x5F7810) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriests_ScalarDtor_516AB0(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516AB0 (slot 2, ret 4, vtable 0x5F7844) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsRoman_ScalarDtor_516C60(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516C60 (slot 2, ret 4, vtable 0x5F7934) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsViking_ScalarDtor_516C90(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516C90 (slot 2, ret 4, vtable 0x5F78F8) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsMaya_ScalarDtor_516CC0(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516CC0 (slot 2, ret 4, vtable 0x5F78BC) */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForcePriestsTrojan_ScalarDtor_516CF0(game::ai::taskforce::CAITaskForce *self, uint32_t flags); /* 0x516CF0 (slot 2, ret 4, vtable 0x5F7880) */
void CC_THISCALL S4R_CAITaskForce_SetState37(game::ai::taskforce::CAITaskForce *self, uint32_t v);       /* 0x5167D0 (thiscall, one stack argument, ret 4) */
void CC_THISCALL S4R_CAITaskForce_SetFlag2000(game::ai::taskforce::CAITaskForce *self);                       /* 0x514A80 (thiscall, ret 0) */
void CC_THISCALL S4R_CAITaskForce_SetObjectDword40(game::ai::taskforce::CAITaskForce *self);                  /* 0x5149D0 (thiscall, ret 0) */
void CC_THISCALL S4R_CAITaskForce_SetObjectFlags(game::ai::taskforce::CAITaskForce *self, uint32_t kind, uint32_t id, uint32_t bits); /* 0x514C50 (thiscall, ret 0xC) */
uint8_t CC_THISCALL S4R_CAITaskForce_AssignKind_517A20(game::ai::taskforce::CAITaskForce *self, uint32_t kind, uint32_t id, uint32_t bits); /* 0x517A20 (thiscall, ret 0xC) */
uint8_t CC_THISCALL S4R_CAITaskForce_AssignKindTable_517C10(game::ai::taskforce::CAITaskForce *self, uint32_t kind, uint32_t id, uint32_t bits); /* 0x517C10 (thiscall, ret 0xC) */
uint8_t CC_THISCALL S4R_CAITaskForce_FirstMemberPosition(game::ai::taskforce::CAITaskForce *self, uint32_t *xOut, int32_t *yOut); /* 0x514A30 (thiscall, two stack arguments, ret 8) */
void CC_THISCALL S4R_CAITaskForceReservoir_Slot10(game::ai::taskforce::CAITaskForce *self);                                         /* 0x50CB20 (slot 10, ret 0) */
uint8_t CC_THISCALL S4R_CAITaskForceDerived_Slot8(void *self, uint32_t kind, uint32_t b, uint32_t c); /* 0x516D20 (slot 8, ret 0xC) */
void CC_THISCALL S4R_CAITaskForce_UnlinkPartner(game::ai::taskforce::CAITaskForce *self);                                    /* 0x5149B0 (ret 0) */
void CC_CDECL S4R_CAITaskForce_UnlinkGlobal(game::ai::taskforce::CAITaskForce *tf);                                          /* 0x515530 (cdecl, ret 0) */
/* the persistence shared by the eleven derived task force vtables (their class is not named yet; see CAITaskForce.cpp) */
void CC_STDCALL S4R_TaskForceFields_Load(void *self, io::stream::CMemStream &stream);                                               /* 0x515B70 (slot 0, ret 8) */
void CC_STDCALL S4R_CAITaskForceBase_Load(void *self, io::stream::CMemStream &stream);                                                            /* 0x514A90 (slot 0, ret 8) */
void CC_STDCALL S4R_CAITaskForceBase_Save(void *self, io::stream::CMemStream &stream);                                                            /* 0x514B70 (slot 1, ret 8) */
void CC_STDCALL S4R_TaskForceFields_Save(void *self, io::stream::CMemStream &stream);                                               /* 0x515BD0 (slot 1, ret 8) */

void CC_THISCALL S4R_CAITaskForceDerived_ClearTargets_515C30(void *self); /* 0x515C30 (thiscall, no arguments, plain ret) */
bool CC_THISCALL S4R_CAITaskForceDerived_ResolveTarget_515FD0(void *self); /* 0x515FD0 (thiscall, plain ret, bool) */
bool CC_THISCALL S4R_CAITaskForceDerived_SetCurrent_516130(void *self, int32_t value); /* 0x516130 (slot 11, thiscall, ret 4, returns true) */
bool CC_THISCALL S4R_CAITaskForceDerived_ScanPath_515C60(void *self);      /* 0x515C60 (thiscall, plain ret, bool) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_KindSearch_517120(void *self, int32_t type, int32_t a2, int32_t a3, int32_t unused); /* 0x517120 (thiscall, ret 0x10) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_NearestObject_517650(void *self, int32_t type, int32_t a2, int32_t a3, int32_t unused); /* 0x517650 (thiscall, ret 0x10) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_RandomSpot_517490(void *self, int32_t type, int32_t a2, int32_t a3, int32_t unused); /* 0x517490 (thiscall, ret 0x10) */
int32_t CC_THISCALL S4R_CAITaskForceDerived_TypeSearch_5172B0(void *self, int32_t type, int32_t a2, int32_t a3, int32_t unused); /* 0x5172B0 (thiscall, ret 0x10) */
int32_t CC_CDECL S4R_AIWeightedPick_5170A0(const int32_t *values, const int32_t *weights, int32_t count); /* 0x5170A0 (cdecl, plain ret) */
int32_t CC_CDECL S4R_CAITaskForceDerived_PickFromFour_517000(int32_t idx0, int32_t w0, int32_t idx1, int32_t w1, int32_t idx2, int32_t w2, int32_t w3, uint32_t mask); /* 0x517000 (cdecl, plain ret) */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_5171B0(void *self, uint32_t flags); /* 0x5171B0 (stdcall, ret 8; vtable slot 0) */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_516F40(void *self, uint32_t flags); /* 0x516F40 (stdcall, ret 8; vtable slot 15) */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_517380(void *self, uint32_t flags); /* 0x517380 (stdcall, ret 8) */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_517580(void *self, uint32_t flags); /* 0x517580 (stdcall, ret 8) */
#endif

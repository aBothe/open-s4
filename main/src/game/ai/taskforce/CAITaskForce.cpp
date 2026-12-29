/**
 * @file CAITaskForce.cpp
 * @brief CAITaskForce (namespace game::ai): the base task force and its candidate list
 * @details
 *   Base: scalar dtor 0x514700, body 0x514720, Delete 0x514750, AddChild 0x5147B0 (slot 5, links a member into the child list),
 *   RemoveChild 0x5148A0, ClearChildren 0x514940, UnlinkPartner 0x5149B0, UnlinkGlobal 0x515530, FirstMemberPosition 0x514A30
 *   (the first member's packed position), SetFlag2000 0x514A80, SetObjectDword40 0x5149D0, SetObjectFlags 0x514C50.
 *   Save and load (slots 1 and 0): 0x514B70 and 0x514A90, stdcall, with the tags 0xA59E0100 to 0xA59E0103.
 *   Candidates (used by CAIAgentGeologists and CAIAgentPioneers): AddCandidate 0x514870 and RemoveCandidate 0x514910.
 *   Slots 8 and 9 are stubs (0x50CB00 returns false, 0x50CB10 returns true), shared with other classes' vtables.
 *   Kinds: AssignKind 0x517A20 and AssignKindTable 0x517C10 (kinds 0 to 14 through a jump table).
 *   The derived task forces are in CAITaskForceDerived.cpp and the squad in CAITaskForceSquad.cpp; the reservoir in
 *   CAITaskForceReservoir.cpp.
 */

/* game/ai/CAITaskForce.cpp - CAITaskForce: destructors, the child list, the partner and the global list */
#include "game/ai/config/CAIConfigInt.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/ai/CAIMain.hpp"
#include "s4.h"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"
#include "game/CPlayerManager.hpp"
#include "game/ai/taskforce/CAITaskForceDerived.hpp"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"
#include "game/ai/taskforce/CAINearbyCounts.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/taskforce/CAITaskForceGroup.hpp"
#include "game/ai/AIMapCells.hpp"
#include "TestSwitches.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/astar/AStarTiling.hpp"
#include "io/stream/CMemStream.hpp"

using game::simulation::ObjectFlags;

namespace game::ai::taskforce {

/* the flag bits of the task force */
#define AI_TF_FLAG_1000  0x1000u
#define AI_TF_FLAG_2000  0x2000u

/* 0x5149B0: mov eax,[ecx+2C]; if (eax) { [eax+2C]=0; [ecx+2C]=0 } */
void CAITaskForce::UnlinkPartner() {
    CAITaskForce *p = partner;
    if (p) {
        p->partner = nullptr;
        partner = nullptr;
    }
}

/* 0x514970 (thiscall, one stack argument, ret 4). See the header. */
void CAITaskForce::LinkPartner(CAITaskForce *other) {
    UnlinkPartner();
    if (other) {
        other->UnlinkPartner();
        partner = other;
        other->partner = this;
    }
}

/* 0x514940: every member of the child list gets owner, prev and next cleared; then the list is cleared */
void CAITaskForce::ClearChildren() {
    CAITaskForceMember *m = childHead;
    while (m) {
        CAITaskForceMember *next = m->next;
        m->owner = nullptr;
        m->prev = nullptr;
        m->next = nullptr;
        m = next;
    }
    childCount = 0;
    childHead = nullptr;
    childTail = nullptr;
}

/* 0x5148A0 (thiscall, one argument, ret 4): a member that belongs to another task force is not removed (returns 2) */
uint32_t CAITaskForce::RemoveChild(CAITaskForceMember *member) {
    if (!member)
        return AI_TF_REMOVE_NULL;
    if (member->owner != this)
        return AI_TF_REMOVE_NOT_OWNED;
    CAITaskForceMember *prev = member->prev;
    CAITaskForceMember *next = member->next;
    if (prev)
        prev->next = next;
    else
        childHead = next;
    if (next)
        next->prev = prev;
    else
        childTail = prev;
    member->owner = nullptr;
    member->prev = nullptr;
    member->next = nullptr;
    if (childCount > 0)
        --childCount;
    return AI_TF_REMOVE_DONE;
}

/* 0x5147B0 (slot 5, thiscall, two stack arguments, ret 8): the member is linked in; mode 1 puts it at the front.
   A member already at the place of the mode is kept (returns 1). Else it leaves its old owner through the owner's
   slot 6 (the RemoveChild of the owner's class) and is linked at the place (returns 3). Null: returns 0. */
uint32_t CAITaskForce::AddChild(CAITaskForceMember *member, uint32_t mode) {
    if (!member)
        return 0;
    if (member->owner == this) {
        if (mode == 1) {
            if (childHead == member)
                return 1;
        } else if (mode == 2) {
            if (childTail == member)
                return 1;
        } else {
            return 1;
        }
    }
    if (CAITaskForce *oldOwner = member->owner) {
        oldOwner->CallRemoveChild(member);
    }
    member->owner = this;
    if (mode == 1) {
        CAITaskForceMember *head = childHead;
        member->prev = nullptr;
        member->next = head;
        if (head)
            head->prev = member;
        else
            childTail = member;
        childHead = member;
    } else {
        CAITaskForceMember *tail = childTail;
        member->prev = tail;
        member->next = nullptr;
        if (tail)
            tail->next = member;
        else
            childHead = member;
        childTail = member;
    }
    member->stamp = 0;
    ++childCount;
    flags |= 0x0C000000u;
    return 3;
}

CAITaskForce *&CAITaskForce::GlobalHead() { return CAITaskForceGlobals::Instance().head; }
CAITaskForce *&CAITaskForce::GlobalTail() { return CAITaskForceGlobals::Instance().tail; }
int32_t &CAITaskForce::GlobalCount() { return CAITaskForceGlobals::Instance().count; }

/* 0x515530 (cdecl, one argument, ret 0): the neighbours are linked to each other; the head and the tail follow;
   when the list is empty the tail is the head (which is null then too) */
void CAITaskForce::UnlinkGlobal(CAITaskForce *tf) {
    if (!tf)
        return;
    CAITaskForce *prev = tf->globalPrev;
    CAITaskForce *next = tf->globalNext;
    if (prev)
        prev->globalNext = next;
    else
        GlobalHead() = next;
    if (next)
        next->globalPrev = prev;
    if (GlobalTail() == tf)
        GlobalTail() = next;
    if (!GlobalTail())
        GlobalTail() = GlobalHead();
    tf->globalPrev = nullptr;
    tf->globalNext = nullptr;
    if (GlobalCount() > 0)
        --GlobalCount();
}

/* 0x514690 (thiscall, four stack arguments, ret 0x10; returns this): the base constructor. It stores the vtable, the list index
   (listIndexIn) and the subtype (subtypeIn), clears the links, the counts, the stamps and the object fields, sets the flags to
   flagsA | flagsB, then links the task force on the global list (0x5154F0). The +0x30 field is not written. */
CAITaskForce *CAITaskForce::Construct(uint32_t flagsA, int32_t listIndexIn, int32_t subtypeIn, uint32_t flagsB) {
    vtable = VTBL_CAITaskForce;
    listIndex = listIndexIn;
    subtype = subtypeIn;
    childCount = 0;
    childHead = nullptr;
    childTail = nullptr;
    globalPrev = nullptr;
    globalNext = nullptr;
    listPrev = nullptr;
    listNext = nullptr;
    owner = nullptr;
    partner = nullptr;
    stateCountdown = 0;
    subState = 0;
    resumeSubState = 0;
    state = 0;
    flags = flagsA | flagsB;
    objectId = 0;
    objectDword = 0;
    flagsStamp = 0;
    stateStamp = 0;
    waitTime = 0;
    LinkGlobal(this);
    return this;
}

/* 0x5154F0 (cdecl, one argument, ret 0): links a task force at the head of the global list. Its previous link is cleared; the
   old head (if any) gets it as its previous neighbour; an empty list also sets the tail; the count goes up. No null check,
   as in the original (a null argument faults on the first store). */
void CAITaskForce::LinkGlobal(CAITaskForce *tf) {
    tf->globalPrev = nullptr;
    CAITaskForce *head = GlobalHead();
    tf->globalNext = head;
    if (head)
        head->globalPrev = tf;
    else
        GlobalTail() = tf;
    GlobalHead() = tf;
    ++GlobalCount();
}

/* 0x5154E0 (cdecl, no arguments, ret 0): the number of task forces on the global list (the count at 0x807070). */
int32_t CAITaskForce::TotalNumberOfTaskForces() {
    return GlobalCount();
}

/* 0x5155A0 (cdecl, no arguments, ret 0): debug check. It walks the global list from the head (count of the nodes) and compares
   the count with TotalNumberOfTaskForces(): "%i task forces." when they agree, otherwise "%i task forces, but
   TotalNumberOfTaskForces() returns %i!". Only a trace line; no state changes. Its callers are not known (see the docs). */
void CAITaskForce::CheckGlobalCount() {
    int32_t walked = 0;
    for (CAITaskForce *tf = GlobalHead(); tf; tf = tf->globalNext)
        ++walked;
    int32_t total = TotalNumberOfTaskForces();
    if (walked == total)
        S4R_Trace("%i task forces.", walked);
    else
        S4R_Trace("%i task forces, but TotalNumberOfTaskForces() returns %i!", walked, total);
}

/* 0x514720: the vtable is stored first, then the partner, the owner's list, the children and the global list are released */
void CAITaskForce::DtorBody() {
    vtable = VTBL_CAITaskForce;
    UnlinkPartner();
    if (owner)
        owner->RemoveTaskForce(this);
    ClearChildren();
    UnlinkGlobal(this);
}

/* 0x514700 (slot 2, thiscall, one argument, ret 4): the destructor body, then the object is freed when bit 0 is set */
CAITaskForce *CAITaskForce::ScalarDtor(uint32_t flags) {
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x514750 (slot 3, ret 0): this->vtable[2](1), the scalar destructor that frees the object (the caller checks for null) */
void CAITaskForce::Delete() {
    CallScalarDtor(1);
}

/* 0x5167D0 (thiscall, one stack argument, ret 4): sets the state byte to the argument, and when it changes stamps the time */
void CAITaskForce::SetState(uint32_t v) {
    if (static_cast<uint32_t>(state) != v) {
        state = static_cast<uint8_t>(v);
        stateStamp = game::ai::CAIMain::GameTick();
    }
}

/* 0x514760 (thiscall, one stack argument, ret 4): see the header. The list of a subtype is read from the table at 0x5F75C0. */

void CAITaskForce::SetSubtype(int32_t newSubtype) {
    if (subtype == newSubtype)
        return;
    if (static_cast<int32_t>(game::ai::CAIMain::SquadTypeTable()[newSubtype]) != listIndex)
        return;
    if (owner != nullptr) {
        owner->subtypeCounts[subtype] -= 1;
        owner->subtypeCounts[newSubtype] += 1;
    }
    subtype = newSubtype;
}

/* 0x514A80 (thiscall, ret 0): sets bit 0x2000 of the flags */
void CAITaskForce::SetFlag2000() {
    flags |= AI_TF_FLAG_2000;
}

/* 0x5149D0 (thiscall, ret 0): the object dword becomes the object dword at +4 of the object id (ObjectDword4), and bit 0x1000 is set in the flags */
void CAITaskForce::SetObjectDword() {
    uint32_t value = ObjectDword4(static_cast<int32_t>(objectId));
    uint32_t newFlags = flags | AI_TF_FLAG_1000;
    objectDword = value;
    flags = newFlags;
}

/* 0x514C50 (thiscall, three stack arguments, ret 0xC): the kind goes to flags bits 4 and up (the bits 4..15 and 26, 27 are
   cleared first, the low bits and the others are kept), the bits are or-ed in; the id goes to +0x3C, the object dword to 0,
   and the AI clock to +0x44 */
void CAITaskForce::SetObjectFlags(uint32_t kind, uint32_t id, uint32_t bits) {
    flags = (flags & 0xF3FF000Fu) | (kind << 4) | bits;
    objectDword = 0;
    objectId = id;
    flagsStamp = game::ai::CAIMain::GameTick();
}

/* 0x514A30 (thiscall, two stack arguments, ret 8): the first member's id gives its packed position; the x (low word) goes to
   the first output and the y (high word, signed) to the second, returns true. With no member both outputs are -1 and the
   result is false. */
uint8_t CAITaskForce::FirstMemberPosition(uint32_t *xOut, int32_t *yOut) {
    CAITaskForceMember *member = childHead;
    if (!member) {
        *xOut = 0xFFFFFFFFu;
        *yOut = -1;
        return 0;
    }
    uint32_t id = member->id;
    const game::map::MapPosition packed = ObjectPackedPosition(id);
    *xOut = static_cast<uint32_t>(packed.X());
    *yOut = packed.Y();
    return 1;
}

/* 0x5149F0 (thiscall, one stack argument: the mode, ret 4). See the header. */
uint8_t CAITaskForce::TestFlagMode(uint32_t mode) {
    if (mode == 2)
        return (flags & 0x2000u) != 0;
    if (mode == 1 && (flags & 0x1000u) != 0)
        return game::ai::ObjectFlag24Or25AndSerial(objectId, objectDword);
    return 0;
}

/* 0x50CB00 (slot 8, ret 0xC): the base answer, false; the arguments are not read */
uint32_t CAITaskForce::Slot8(uint32_t a, uint32_t b, uint32_t c) {
    (void)a;
    (void)b;
    (void)c;
    return 0;
}

/* 0x50CB10 (slot 9, ret 4): the base answer, true */
uint32_t CAITaskForce::Slot9(uint32_t a) {
    (void)a;
    return 1;
}

/* 0x517A20 (thiscall, three stack arguments, ret 0xC; returns a bool): the kind assignment (see the header). */
uint8_t CAITaskForce::AssignKind(uint32_t kind, uint32_t id, uint32_t bits) {
    SetObjectFlags(kind, id, bits);
    SetCurrent(-1);
    subState = 0;
    resumeSubState = 0;
    SetState(1);
    stateCountdown = 0;
    if (kind == 0) {
        return 1;
    }
    if (kind == 5) {
        SetFlag2000();
        SetCurrent(static_cast<int32_t>(id));
        subState = 0x66;
        resumeSubState = 2;
        SetState(2);
        return 1;
    }
    return 0;
}

/* 0x517C10 (thiscall, three stack arguments, ret 0xC; returns a bool): the kind table (see the header). */
uint8_t CAITaskForce::AssignKindTable(uint32_t kind, uint32_t id, uint32_t bits) {
    /* the case of each kind 0..14 (the index table at 0x517D50); the jump table at 0x517D38 has six cases */
    static const uint8_t kKindCase[15] = {0, 1, 5, 2, 5, 5, 5, 1, 5, 3, 4, 5, 5, 5, 3};
    SetObjectFlags(kind, id, bits);
    SetCurrent(-1);
    subState = 0;
    resumeSubState = 0;
    SetState(1);
    stateCountdown = 0;
    if (kind > 0xE) {
        return 0;
    }
    switch (kKindCase[kind]) {
    case 0:
        return 1;
    case 1:
        SetFlag2000();
        SetCurrent(static_cast<int32_t>(id));
        subState = 0x66;
        resumeSubState = 0;
        SetState(2);
        return 1;
    case 2:
        SetFlag2000();
        /* AssignKindTable is in the vtables of CAITaskForceEx classes only */
        if (!S4R_CAITaskForceDerived_ScanPath_515C60(static_cast<CAITaskForceEx *>(this))) {
            return 0;
        }
        subState = 0x66;
        resumeSubState = 0;
        SetState(2);
        return 1;
    case 3:
        SetFlag2000();
        subState = 0x70;
        resumeSubState = 0;
        SetState(6);
        return 1;
    case 4:
        subState = 0x6B;
        resumeSubState = 0;
        SetState(9);
        return 1;
    default:
        return 0;
    }
}

/* 0x514870 (thiscall, two stack arguments (the id, the mode), ret 8): the object of the id (0x508400, cdecl, flag 1) is
   linked into this list through the vtable slot 5 (AddChild) with the mode; no object: returns 0. */
uint32_t CAITaskForce::AddCandidate(uint32_t id, uint32_t mode) {
    CAITaskForceMember *member = (S4R_AIObjectTable_AttachRecord(id, 1));
    if (!member)
        return 0;
    return CallAddChild(member, mode);
}

/* 0x514910 (thiscall, one stack argument (the id), ret 4): the object of the id (0x508400, cdecl, flag 0) is removed
   through the vtable slot 6 (RemoveChild); no object: returns 2. */
uint32_t CAITaskForce::RemoveCandidate(uint32_t id) {
    CAITaskForceMember *member = (S4R_AIObjectTable_AttachRecord(id, 0));
    if (!member)
        return 2;
    return CallRemoveChild(member);
}

/* 0x515030 (cdecl, no arguments, ret 0): when the flag at 0x80727C is set, the flag is cleared and every task force of the global
   list is deleted through slot 2 (the scalar deleting destructor, flag 1). The destructor unlinks the object, so the head is read
   again after each call, as the original does. */
void CAITaskForce::DeleteAll()
{
    if (ResetFlag() == 0u)
        return;
    ResetFlag() = 0u;
    CAITaskForce *node = GlobalHead();
    while (node != nullptr) {
        node->CallScalarDtor(1u);
        node = GlobalHead();
    }
}

/* 0x515010 (cdecl, no arguments, ret 0): DeleteAll, then the flag at 0x80727C is set to 1 and the 0x82 dwords from 0x807070 are zeroed
   (rep stosd; the range ends below the flag). The caller is CAIMain::Start. */
void CAITaskForce::Reset()
{
    DeleteAll();
    ResetFlag() = 1u;
    __builtin_memset(&GlobalCount(), 0, 0x82u * 4u);
}

/* 0x5153F0 (cdecl, no arguments, ret 0): the step of the global list. count = [0x807070]; the remainder is count % 8 (C) plus the
   phase at 0x807074; the budget is count / 8 (C), plus one when the remainder reaches 8 (then 8 is taken off it). The phase is stored
   before the budget test. With a budget above zero the walk starts at the cursor 0x80707C (the head when the cursor is null; an empty
   list returns). Each task force: byte +0x34 becomes byte - 8 (0 when it was 8 or less); the next task force is read first; a zero
   byte calls slot 10 (thiscall, no arguments). A null next sends the cursor back to the head and ends the step; else the walk
   goes on until the budget is used, and the cursor is the last next task force. */
void CAITaskForce::Step()
{
    const int32_t count = GlobalCount();
    int32_t acc = count % 8 + StepPhase();
    int32_t budget = count / 8;
    if (acc >= 8) {
        ++budget;
        acc -= 8;
    }
    StepPhase() = acc;
    if (budget <= 0)
        return;

    CAITaskForce *node = GlobalTail(); /* the walk cursor (the same word as the tail, 0x80707C) */
    if (node == nullptr) {
        node = GlobalHead();
        if (node == nullptr)
            return;
    }
    for (int32_t done = 0;;) {
        const uint8_t v = node->stateCountdown;
        const uint8_t nv = (v > 8u) ? static_cast<uint8_t>(v - 8u) : static_cast<uint8_t>(0u);
        node->stateCountdown = nv;
        CAITaskForce *next = node->globalNext;
        if (nv == 0u)
            ((void (CC_THISCALL *)(void *))VFUNC(node, 10))(node);  /* slot 10: name differs per vtable, left as VFUNC */
        if (next == nullptr) {
            GlobalTail() = GlobalHead();
            return;
        }
        node = next;
        ++done;
        if (done >= budget)
            break;
    }
    GlobalTail() = node;
}

/* 0x515490 (cdecl, one argument: the id, ret 0): for an id above zero (a signed test, as the original), the id's record (AttachRecord,
   0x508400, flag 0) is taken out of its task force: when it has an owner, the owner's slot 6 (RemoveChild) runs on the record. */
void CAITaskForce::RemoveOwnedById(int32_t id)
{
    if (id <= 0)
        return;
    CAITaskForceMember *record = game::ai::AttachRecord(static_cast<uint32_t>(id), 0u);
    if (record == nullptr || record->owner == nullptr)
        return;
    CAITaskForce *owner = record->owner;
    owner->CallRemoveChild(record);
}

} /* namespace game::ai::taskforce */

using game::ai::taskforce::CAITaskForce;

/* 0x514700 (slot 2) */
CAITaskForce *CC_THISCALL S4R_CAITaskForce_ScalarDtor(CAITaskForce *self, uint32_t flags) {
    return self->ScalarDtor(flags);
}

/* 0x514720 */
void CC_THISCALL S4R_CAITaskForce_DtorBody(CAITaskForce *self) {
    self->DtorBody();
}

/* 0x50CB30 (CAITaskForceReservoir slot 2, ret 4): scalar deleting destructor, base body then optional free */
CAITaskForce *CC_THISCALL S4R_CAITaskForceReservoir_ScalarDtor(CAITaskForce *self, uint32_t flags) {
    self->DtorBody();
    if (flags & 1)
        game_delete(self);
    return self;
}

/* 0x50CB20 (CAITaskForceReservoir slot 10, ret 0): empty */
void CC_THISCALL S4R_CAITaskForceReservoir_Slot10(CAITaskForce *self) {
    (void)self;
}

/*
 * 0x516D20 (slot 8, thiscall, three stack args, ret 0xC), shared by five derived vtables
 * (0x5F7844, 0x5F78BC, 0x5F7934, 0x5F7880, 0x5F78F8): (re)start the task force for `kind`.
 * Returns true for kind 0 and 6, false for any other kind.
 */
uint8_t CC_THISCALL S4R_CAITaskForceDerived_Slot8(game::ai::taskforce::CAITaskForceDerived *self, uint32_t kind, uint32_t b, uint32_t c) {
    self->SetObjectFlags(kind, b, c);
    self->SetCurrent(-1);
    self->subState = 0;
    self->resumeSubState = 0;
    if (self->state != 1) {
        self->state = 1;
        self->stateStamp = game::ai::CAIMain::GameTick();
    }
    self->stateCountdown = 0;
    self->nextTime60 = 0;
    if (kind == 0)
        return 1;
    if (kind != 6)
        return 0;
    self->resumeSubState = 0;
    self->subState = 0x6A;
    if (self->state != 7) {
        self->state = 7;
        self->stateStamp = game::ai::CAIMain::GameTick();
    }
    return 1;
}

/* 0x514760 */
void CC_THISCALL S4R_CAITaskForce_SetSubtype(CAITaskForce *self, int32_t newSubtype) { self->SetSubtype(newSubtype); }

/* 0x5167D0 */
void CC_THISCALL S4R_CAITaskForce_SetState37(CAITaskForce *self, uint32_t v) { self->SetState(v); }

/* 0x514A80 */
void CC_THISCALL S4R_CAITaskForce_SetFlag2000(CAITaskForce *self) { self->SetFlag2000(); }

/* 0x5149D0 */
void CC_THISCALL S4R_CAITaskForce_SetObjectDword40(CAITaskForce *self) { self->SetObjectDword(); }

/* 0x514C50 */
void CC_THISCALL S4R_CAITaskForce_SetObjectFlags(CAITaskForce *self, uint32_t kind, uint32_t id, uint32_t bits) {
    self->SetObjectFlags(kind, id, bits);
}

uint8_t CC_THISCALL S4R_CAITaskForce_AssignKind_517A20(CAITaskForce *self, uint32_t kind, uint32_t id, uint32_t bits) {
    uint8_t r = self->AssignKind(kind, id, bits);
    /* not a tail call: a jump at the end would hide this slot's ret 0xC from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

uint8_t CC_THISCALL S4R_CAITaskForce_AssignKindTable_517C10(CAITaskForce *self, uint32_t kind, uint32_t id, uint32_t bits) {
    uint8_t r = self->AssignKindTable(kind, id, bits);
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/* 0x514A30 */
uint8_t CC_THISCALL S4R_CAITaskForce_FirstMemberPosition(CAITaskForce *self, uint32_t *xOut, int32_t *yOut) { return self->FirstMemberPosition(xOut, yOut); }

/* 0x5149F0 */
uint8_t CC_THISCALL S4R_CAITaskForce_TestFlagMode(CAITaskForce *self, uint32_t mode) {
    const uint8_t result = self->TestFlagMode(mode);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x514750 (slot 3): the original does nothing for a null object */
void CC_THISCALL S4R_CAITaskForce_Delete(CAITaskForce *self) {
    if (self)
        self->Delete();
}

/* 0x5148A0 (slot 6) */
uint32_t CC_THISCALL S4R_CAITaskForce_RemoveChild(CAITaskForce *self, game::ai::taskforce::CAITaskForceMember *member) {
    return self->RemoveChild(member);
}

/* 0x5147B0 (slot 5) */
uint32_t CC_THISCALL S4R_CAITaskForce_AddChild(CAITaskForce *self, game::ai::taskforce::CAITaskForceMember *member, uint32_t mode) {
    return self->AddChild(member, mode);
}

/* 0x514870 (thiscall, two stack arguments, ret 8) */
uint32_t CC_THISCALL S4R_CAITaskForce_AddCandidate(CAITaskForce *self, uint32_t id, uint32_t mode) {
    return self->AddCandidate(id, mode);
}

/* 0x514910 (thiscall, one stack argument, ret 4) */
uint32_t CC_THISCALL S4R_CAITaskForce_RemoveCandidate(CAITaskForce *self, uint32_t id) {
    return self->RemoveCandidate(id);
}

/* 0x514940 (slot 7) */
void CC_THISCALL S4R_CAITaskForce_ClearChildren(CAITaskForce *self) {
    self->ClearChildren();
}

/* 0x5149B0 */
void CC_THISCALL S4R_CAITaskForce_UnlinkPartner(CAITaskForce *self) {
    self->UnlinkPartner();
}

/* 0x514970 */
void CC_THISCALL S4R_CAITaskForce_LinkPartner(CAITaskForce *self, CAITaskForce *other) {
    self->LinkPartner(other);
    S4R_NO_TAIL_JUMP();
}

/* 0x515530 */
void CC_CDECL S4R_CAITaskForce_UnlinkGlobal(CAITaskForce *tf) {
    CAITaskForce::UnlinkGlobal(tf);
}

/* 0x514690 */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForce_Construct(game::ai::taskforce::CAITaskForce *self, uint32_t flagsA, int32_t listIndexIn, int32_t subtypeIn, uint32_t flagsB) {
    game::ai::taskforce::CAITaskForce *r = self->Construct(flagsA, listIndexIn, subtypeIn, flagsB);
    /* not a tail call: a jump at the end would hide this function's ret 0x10 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x5154F0 */
void CC_CDECL S4R_CAITaskForce_LinkGlobal(CAITaskForce *tf) {
    CAITaskForce::LinkGlobal(tf);
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x5154E0 */
int32_t CC_CDECL S4R_CAITaskForce_TotalNumberOfTaskForces() {
    int32_t r = CAITaskForce::TotalNumberOfTaskForces();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x5155A0 */
void CC_CDECL S4R_CAITaskForce_DeleteAll() {
    CAITaskForce::DeleteAll();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAITaskForce_RemoveOwnedById(int32_t id) {
    CAITaskForce::RemoveOwnedById(id);
    S4R_NO_TAIL_JUMP();
}

/* 0x515010 */
void CC_CDECL S4R_CAITaskForce_Reset_515010() {
    CAITaskForce::Reset();
    S4R_NO_TAIL_JUMP();
}

/* 0x5153F0 */
void CC_CDECL S4R_CAITaskForce_Step_5153F0() {
    CAITaskForce::Step();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CAITaskForce_CheckGlobalCount() {
    CAITaskForce::CheckGlobalCount();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/*
 * 0x515B70 (slot 0) and 0x515BD0 (slot 1): the persistence of CAITaskForceEx, which adds position50 at +0x50 and the targets at
 * +0x54. The eleven derived task force vtables (0x5F6988, 0x5F6958, 0x5F766C, 0x5F76A0,
 * 0x5F7638, 0x5F7810, 0x5F7844, 0x5F78BC, 0x5F7934, 0x5F7880, 0x5F78F8) all use these slots. The base's save and load
 * (0x514A90, 0x514B70, rebuilt as S4R_CAITaskForceBase_Load and _Save) are called first. Tags 0xA59E0200, 0xA59E0202 and 0xA59E0201.
 * The stream is called through its vtable: +0x00 read bytes, +0x04 check (stream, a, b), +0x08 read dword, +0x0C read tag,
 * +0x10 write bytes, +0x14 write dword, +0x18 write tag.
 */
namespace {

const uint32_t kTagFieldsBegin = 0xA59E0200;
const uint32_t kTagFieldsBase = 0xA59E0202;
const uint32_t kTagFieldsEnd = 0xA59E0201;

template <typename Fn>
Fn FieldsVtableSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

} /* namespace */

void CC_STDCALL S4R_TaskForceFields_Load(game::ai::taskforce::CAITaskForceEx *self, io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagFieldsBegin);
    stream.ReadIndex(1, 1);
    S4R_CAITaskForceBase_Load(self, stream);
    stream.ReadDwordExpect(kTagFieldsBase);
    self->position50 = stream.ReadDword();
    stream.ReadIndex(0xC, 0xC);
    stream.Read(self->target, 0xC);
    stream.ReadDwordExpect(kTagFieldsEnd);
}

void CC_STDCALL S4R_TaskForceFields_Save(game::ai::taskforce::CAITaskForceEx *self, io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagFieldsBegin);
    stream << 1;
    S4R_CAITaskForceBase_Save(self, stream);
    stream.WriteTag(kTagFieldsBase);
    stream << static_cast<uint32_t>(self->position50);
    stream << 0xC;
    stream.WriteBytes(self->target, 0xC);
    stream.WriteTag(kTagFieldsEnd);
}

/*
 * 0x514A90 (slot 0, the base load; stdcall, two arguments, ret 8) and 0x514B70 (slot 1, the base save). The load first clears
 * the child list through the virtual slot 7 (0x514940). Then it reads the state bytes at +0x34..+0x37 (one byte each, stored
 * from the low byte of a dword), the dwords at +0x38, +0x3C, +0x40, +0x44, +0x48 and +0x4C, and the member count. For each
 * member id, the id is added again with mode 2 (0x514870) when the object is present and has flag 0x3000000 (0x5082F0).
 * The save writes the same fields, then the child count and the member ids (uint16 at the head of each member). Tags
 * 0xA59E0100, 0xA59E0102, 0xA59E0103 and 0xA59E0101.
 */
namespace {

const uint32_t kTagBaseBegin = 0xA59E0100;
const uint32_t kTagBaseState = 0xA59E0102;
const uint32_t kTagBaseMembers = 0xA59E0103;
const uint32_t kTagBaseEnd = 0xA59E0101;

typedef void (CC_THISCALL *BaseClearChildrenFn)(void *self);

/* original helpers, called on their addresses */

} /* namespace */

void CC_STDCALL S4R_CAITaskForceBase_Load(game::ai::taskforce::CAITaskForce *self, io::stream::CMemStream &stream)
{
    FieldsVtableSlot<BaseClearChildrenFn>(self, 0x1C)(self);
    stream.ReadDwordExpect(kTagBaseBegin);
    stream.ReadIndex(1, 1);
    stream.ReadDwordExpect(kTagBaseState);
    self->stateCountdown = static_cast<uint8_t>(stream.ReadDword());
    self->subState = static_cast<uint8_t>(stream.ReadDword());
    self->resumeSubState = static_cast<uint8_t>(stream.ReadDword());
    self->state = static_cast<uint8_t>(stream.ReadDword());
    self->flags = stream.ReadDword();
    self->objectId = stream.ReadDword();
    self->objectDword = stream.ReadDword();
    self->flagsStamp = stream.ReadDword();
    self->stateStamp = stream.ReadDword();
    self->waitTime = stream.ReadDword();
    stream.ReadDwordExpect(kTagBaseMembers);
    /* signed, as the original (test eax, eax; jle skips the loop for zero and negative counts) */
    int32_t count = static_cast<int32_t>(stream.ReadDword());
    for (int32_t i = 0; i < count; ++i) {
        uint32_t id = stream.ReadDword();
        if (S4R_AIObjectTable_Flag24Or25(id) != 0)
            self->AddCandidate(id, 2);
    }
    stream.ReadDwordExpect(kTagBaseEnd);
}

void CC_STDCALL S4R_CAITaskForceBase_Save(game::ai::taskforce::CAITaskForce *self, io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBaseBegin);
    stream << 1;
    stream.WriteTag(kTagBaseState);
    stream << self->stateCountdown;
    stream << self->subState;
    stream << self->resumeSubState;
    stream << self->state;
    stream << self->flags;
    stream << self->objectId;
    stream << self->objectDword;
    stream << self->flagsStamp;
    stream << self->stateStamp;
    stream << self->waitTime;
    stream.WriteTag(kTagBaseMembers);
    stream << static_cast<uint32_t>(self->childCount);
    game::ai::taskforce::CAITaskForceMember *member = self->childHead;
    while (member != 0) {
        stream << member->id;
        member = member->next;
    }
    stream.WriteTag(kTagBaseEnd);
}

/* 0x50CB00 (slot 8) */
uint32_t CC_THISCALL S4R_CAITaskForce_Slot8(game::ai::taskforce::CAITaskForce *self, uint32_t a, uint32_t b, uint32_t c) { return self->Slot8(a, b, c); }

/* 0x50CB10 (slot 9) */
uint32_t CC_THISCALL S4R_CAITaskForce_Slot9(game::ai::taskforce::CAITaskForce *self, uint32_t a) { return self->Slot9(a); }

/* 0x515C30 (thiscall, no arguments, plain ret): the three target fields of a derived task force (+0x54, +0x58, +0x5C) are
 * set to -1 (no target). Used by the derived slot 8 path (0x516650). */
void CC_THISCALL S4R_CAITaskForceDerived_ClearTargets_515C30(game::ai::taskforce::CAITaskForceEx *self)
{
    S4R_TestSwitchAI(); /* test builds only (TestSwitches.hpp): S4REBUILD_SELFTEST=aidiff or probe, once */
    self->target[0] = -1;
    self->target[1] = -1;
    self->target[2] = -1;
}

/* 0x517720 (thiscall, one stack argument, ret 4): when the child list has a head and the target (+0x54, packed: x low word,
 * y high word) is positive, the first child's id (the word at the head) is placed at the target with the flag (game::ai::PostPlaceEvent, 0x5085F0). */
void CC_THISCALL S4R_CAITaskForceDerived_PostFlagAtTarget_517720(game::ai::taskforce::CAITaskForceEx *self, uint32_t flag)
{
    game::ai::taskforce::CAITaskForceMember *head = self->childHead;
    if (head == nullptr)
        return;
    const int32_t target = self->target[0];
    if (target <= 0)
        return;
    const uint32_t id = head->id;
    const uint32_t x = static_cast<uint32_t>(target) & 0xFFFFu;
    const uint32_t y = static_cast<uint32_t>(target >> 16);
    S4R_AIObjectTable_PostPlaceEvent(id, x, y, flag);
}

/* 0x517750 (thiscall, one stack argument, ret 4): the route to a target object (id). -1 when the id is not positive or the head cell value is not
 * positive (0x5177A0). Otherwise the nearest cell of that kind from the target position (0x508D50, ring 15). A target without a
 * packed position gives -1 from 0x508AB0; the search then starts at x 0xFFFF, y -1, which is off the map, so it also returns -1. */
int32_t CC_THISCALL S4R_CAITaskForceDerived_Route_517750(game::ai::taskforce::CAITaskForceEx *self, int32_t targetId)
{
    if (targetId <= 0)
        return -1;
    const int32_t kind = static_cast<int32_t>(S4R_CAITaskForceDerived_HeadCell_5177A0(self));
    if (kind <= 0)
        return -1;
    const uint32_t packed = S4R_AIObjectTable_Dword4C_508AB0(static_cast<uint32_t>(targetId));
    const int32_t result = S4R_AIMapCell_NearestKind_508D50(kind, static_cast<int32_t>(packed & 0xFFFFu), static_cast<int32_t>(packed) >> 16, 0xF);
    /* not a tail call: a jump at the end would hide this thunk's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

/* 0x5177A0 (thiscall, no arguments, plain ret): the table-B value of the cell of the first child's position; 0 when the child list is
 * empty. The cell is y * stride + x (the stride at 0x7D8948), with the packed position from the object table. */
uint32_t CC_THISCALL S4R_CAITaskForceDerived_HeadCell_5177A0(game::ai::taskforce::CAITaskForceEx *self)
{
    game::ai::taskforce::CAITaskForceMember *head = self->childHead;
    if (head == nullptr)
        return 0;
    const uint32_t id = head->id;
    const uint32_t packed = S4R_AIObjectTable_PackedPosition(id);
    const uint32_t x = packed & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint32_t cell = static_cast<uint32_t>(y * static_cast<int32_t>(game::map::CellStride()) + static_cast<int32_t>(x));
    return S4R_AIMapCell_RecordLowFromB(cell);
}

/* 0x5177D0 (thiscall, no arguments, plain ret): with a positive target count (+0x3C), when the first child's cell value (see 0x5177A0)
 * differs from the cell value of the current position (+0x50, positive), the route to the target (0x517750) is passed to slot 11
 * (SetCurrent). Otherwise nothing happens. */
void CC_THISCALL S4R_CAITaskForceDerived_SubStep_5177D0(game::ai::taskforce::CAITaskForceEx *self)
{
    const int32_t count = static_cast<int32_t>(self->objectId);
    if (count <= 0)
        return;
    const uint32_t headValue = S4R_CAITaskForceDerived_HeadCell_5177A0(self);
    const int32_t current = self->position50;
    uint32_t currentValue = 0;
    if (current > 0) {
        const uint32_t cell = static_cast<uint32_t>((current >> 16) * static_cast<int32_t>(game::map::CellStride()) + (current & 0xFFFF));
        currentValue = S4R_AIMapCell_RecordLowFromB(cell);
    }
    if (headValue == currentValue)
        return;
    const int32_t route = S4R_CAITaskForceDerived_Route_517750(self, count);
    /* slot 11 (0x2C): SetCurrent (0x516130) */
    void **vtable = *reinterpret_cast<void ***>(self);
    reinterpret_cast<bool (CC_THISCALL *)(void *, int32_t)>(vtable[11])(self, route);
}

/* 0x516130 (slot 11, thiscall, one argument, ret 4; returns true): the current position (+0x50) is set to the argument, then the
 * targets are cleared (0x515C30). ScanPath calls slot 11 first with -1. */
bool CC_THISCALL S4R_CAITaskForceDerived_SetCurrent_516130(game::ai::taskforce::CAITaskForceEx *self, int32_t value)
{
    self->position50 = value;
    S4R_CAITaskForceDerived_ClearTargets_515C30(self);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return true;
}

/* 0x515FD0 (thiscall, plain ret; returns a bool): the derived task force's target resolve. When the flag bit 0x2000 of +0x38
 * is clear it returns true. Otherwise the current position (+0x50) is taken from the target (+0x3C) when it is negative; a
 * negative position returns false. The stride is 0x7D8948 and the cell's flag bit 0 (0x508160) decides: an unflagged cell
 * returns true; a flagged one searches the nearest unflagged cell (0x509370) and, when it lies within 16, stores it as the
 * current position (true); otherwise the current position becomes the target and the result is false. */
bool CC_THISCALL S4R_CAITaskForceDerived_ResolveTarget_515FD0(game::ai::taskforce::CAITaskForceEx *self)
{
    if ((self->flags & 0x2000) == 0)
        return true;
    int32_t current = self->position50;
    if (current < 0) {
        current = static_cast<int32_t>(self->objectId);
        self->position50 = current;
    }
    if (current < 0)
        return false;
    const int32_t stride = static_cast<int32_t>(game::map::CellStride());
    const uint32_t cell = static_cast<uint32_t>(current >> 16) * static_cast<uint32_t>(stride) + (static_cast<uint32_t>(current) & 0xFFFF);
    if (S4R_AIMapCell_FlagBit0(cell) == 0)
        return true;
    const int32_t target = static_cast<int32_t>(self->objectId);
    int32_t y = target >> 16;
    int32_t x = target & 0xFFFF;
    const int32_t dist = S4R_AIMapCell_FindUnflaggedOffset_509370(&x, &y);
    if (dist >= 0 && dist < 16) {
        self->position50 = (y << 16) + x;
        return true;
    }
    self->position50 = target;
    return false;
}

/* 0x515C60 (thiscall, plain ret; returns a bool): the derived task force's path scan. Slot 11 is called first with -1. When the
 * first member (+0x10) is missing it returns false. Otherwise the member's object id gives the goal (ObjectPackedPosition),
 * and FindPath(start = +0x3C, goal, result, (+0x38 & 0xF) | 0xA0) fills the result: count at +0xC (must be positive), index at
 * +0x10 and a 16-entry ring at +0x14 walked backwards, one cell per pass. A pass takes the cell's distance from the previous cell
 * (MapCellDistance of the signed coordinate differences) into an accumulator, then tests the cell's record nibble (0x5080D0)
 * against the mask word 0x807724[flags & 0xF]: a set bit continues; the first unmasked cell only raises a flag byte; a later
 * unmasked cell with the accumulator above 0x2D stops the walk. Slot 11 is then called with the stopping cell, and the result is
 * true, when the accumulator is positive; otherwise false. The mask word comes from the table, not from the result. */
bool CC_THISCALL S4R_CAITaskForceDerived_ScanPath_515C60(game::ai::taskforce::CAITaskForceEx *self)
{
    self->SetCurrent(-1);
    game::ai::taskforce::CAITaskForceMember *member = self->childHead;
    if (member == nullptr)
        return false;
    const game::map::MapPosition goal = game::ai::ObjectPackedPosition(member->id);
    const uint32_t start = self->objectId;
    const uint32_t flags = (self->flags & 0xFu) | 0xA0u;
    uint8_t result[0x58];
    if (S4R_AStarTiling_FindPath(start, goal, result, flags) == 0)
        return false;
    const uint32_t mask = game::ai::AIMaskTables::SearchMasks()[flags & 0xFu];
    int32_t count = *reinterpret_cast<const int32_t *>(result + 0xC);
    if (count <= 0)
        return false;
    int32_t index = *reinterpret_cast<const int32_t *>(result + 0x10);
    const uint32_t *ring = reinterpret_cast<const uint32_t *>(result + 0x14);
    const int32_t stride = static_cast<int32_t>(game::map::CellStride());
    int32_t acc = 0;
    bool flagged = false;
    uint32_t prev = start;
    uint32_t cur = 0;
    do {
        cur = ring[index];
        if (count > 0) {
            --count;
            index = (index - 1) & 0xF;
        }
        const int32_t curY = static_cast<int32_t>(cur) >> 16;
        const int32_t curX = static_cast<int32_t>(cur & 0xFFFFu);
        const int32_t prevY = static_cast<int32_t>(prev) >> 16;
        const int32_t prevX = static_cast<int32_t>(prev & 0xFFFFu);
        acc += game::ai::MapCellDistance(curX - prevX, curY - prevY);
        const game::map::CellIndex cell = game::map::GridIndex(static_cast<uint32_t>(curX), static_cast<uint32_t>(curY), static_cast<uint32_t>(stride));
        prev = cur;
        const uint32_t nibble = game::ai::MapCellRecordNibble(cell);
        const int32_t bit = static_cast<int32_t>(1u << (nibble & 31u)) >> 1;
        if ((mask & static_cast<uint32_t>(bit)) == 0) {
            if (!flagged)
                flagged = true;
            else if (acc > 0x2D)
                break;
        }
    } while (count > 0);
    if (acc <= 0)
        return false;
    self->SetCurrent(static_cast<int32_t>(cur));
    return true;
}

/* 0x517120 (thiscall, ret 0x10; the fourth dword is never read): the derived task force's kind search. Type 4 runs the cell
 * search 0x51CAE0 (original; startX, startY, 15, radius 0x24, mask (1 << flags) >> 1, where flags = +0x38 & 0xF); when that result is
 * not positive it falls back to S4R_AIMapCell_SearchShiftedBit_51D180 (startX, startY, 0x14, flags). Types 5 and 6 use
 * S4R_AIMapCell_SearchTable807724_51D150 (startX, startY, 0x14, flags). Any other type returns -1. */
int32_t CC_THISCALL S4R_CAITaskForceDerived_KindSearch_517120(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    (void)unusedArg;
    const uint32_t flags = self->flags & 0xFu;
    if (type == 4) {
        const int32_t mask = static_cast<int32_t>((1u << flags) >> 1);
        const int32_t found = S4R_AIMapCell_Search_51CAE0(startX, startY, 0xF, 0x24, mask);
        if (found > 0)
            return found;
        return S4R_AIMapCell_SearchShiftedBit_51D180(startX, startY, 0x14, static_cast<int32_t>(flags));
    }
    if (type == 5 || type == 6)
        return S4R_AIMapCell_SearchTable807724_51D150(startX, startY, 0x14, static_cast<int32_t>(flags));
    return -1;
}

/* 0x517650 (thiscall, ret 0x10; the fourth dword is never read): the derived task force's nearest-object search. Type 4 runs
 * S4R_AIMapCell_NearestSameCount_51DA40 (startX, startY, radius 0x14, mask (1 << flags) >> 1, flags = +0x38 & 0xF) into a local pair;
 * when its id is zero the result is -1, otherwise the object's packed position (+0x18). Type 6 uses
 * S4R_AIMapCell_SearchTable807724_51D150 (startX, startY, 0x14, flags). Types 5 and any other type return -1. */
int32_t CC_THISCALL S4R_CAITaskForceDerived_NearestObject_517650(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    (void)unusedArg;
    const uint32_t flags = self->flags & 0xFu;
    if (type == 4) {
        const int32_t mask = static_cast<int32_t>((1u << flags) >> 1);
        int32_t out[2] = {0, 0};
        S4R_AIMapCell_NearestSameCount_51DA40(out, startX, startY, 0x14, static_cast<uint32_t>(mask));
        if (out[0] == 0)
            return -1;
        return static_cast<int>(game::simulation::CObjectList::Instance()[out[0]]->pos);
    }
    if (type == 6)
        return S4R_AIMapCell_SearchTable807724_51D150(startX, startY, 0x14, static_cast<int32_t>(flags));
    return -1;
}

/* 0x517490 (thiscall, ret 0x10; the fourth dword is never read): the derived task force's spot search. Type 4 draws up to five
 * points: x and y are 0x10 + (draw % span) with span = the global at 0x7D8948 minus 0x20 (each draw is one AI generator step,
 * the high word of the new seed). For each point S4R_AIMapCell_FindUnflaggedOffset_509370 looks for an unflagged cell; the
 * first found is returned packed as (y << 16) + x. None found, or span <= 0, returns -1. Type 5 uses
 * S4R_AIMapCell_SearchTable807724_Radius8_51D0F0 (startX, startY, 0x14, flags); type 6 uses S4R_AIMapCell_SearchShiftedBit_51D180;
 * other types return -1. */
int32_t CC_THISCALL S4R_CAITaskForceDerived_RandomSpot_517490(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    (void)unusedArg;
    if (type == 4) {
        const int32_t span = static_cast<int32_t>(game::map::CellStride()) - 0x20;
        if (span <= 0)
            return -1;
        for (int32_t tries = 0; tries < 5; ++tries) {
            const uint32_t sx = AIRandom().Step();
            int32_t x = static_cast<int32_t>((sx >> 16) % static_cast<uint32_t>(span)) + 0x10;
            const uint32_t sy = AIRandom().Step();
            int32_t y = static_cast<int32_t>((sy >> 16) % static_cast<uint32_t>(span)) + 0x10;
            if (S4R_AIMapCell_FindUnflaggedOffset_509370(&x, &y) >= 0)
                return static_cast<int32_t>(static_cast<uint32_t>(y) << 16) + x;
        }
        return -1;
    }
    const uint32_t flags = self->flags & 0xFu;
    if (type == 5)
        return S4R_AIMapCell_SearchTable807724_Radius8_51D0F0(startX, startY, 0x14, static_cast<int32_t>(flags));
    if (type == 6)
        return S4R_AIMapCell_SearchShiftedBit_51D180(startX, startY, 0x14, static_cast<int32_t>(flags));
    return -1;
}

/* 0x5172B0 (thiscall, ret 0x10; the fourth dword is never read): the derived task force's type search. Type 4 and type 6 use
 * S4R_AIMapCell_SearchTable807724_51D150 (startX, startY, 0x14, flags); type 5 uses S4R_AIMapCell_SearchShiftedBit_51D180. Type 7
 * runs the nearest same-count search 0x51DA40 with the mask at 0x807724 + 4*flags; when it finds nothing the result is -1,
 * otherwise the +0x4C dword of the found object (0x508AB0). Other types return -1. flags = +0x38 & 0xF. */
int32_t CC_THISCALL S4R_CAITaskForceDerived_TypeSearch_5172B0(game::ai::taskforce::CAITaskForceDerived *self, int32_t type, int32_t startX, int32_t startY, int32_t unusedArg)
{
    (void)unusedArg;
    const uint32_t flags = self->flags & 0xFu;
    if (type == 4 || type == 6)
        return S4R_AIMapCell_SearchTable807724_51D150(startX, startY, 0x14, static_cast<int32_t>(flags));
    if (type == 5)
        return S4R_AIMapCell_SearchShiftedBit_51D180(startX, startY, 0x14, static_cast<int32_t>(flags));
    if (type == 7) {
        const uint32_t mask = game::ai::AIMaskTables::SearchMasks()[flags];
        int32_t out[2] = {0, 0};
        if (S4R_AIMapCell_NearestSameCount_51DA40(out, startX, startY, 0x14, mask) == 0)
            return -1;
        return static_cast<int32_t>(S4R_AIObjectTable_Dword4C_508AB0(static_cast<uint32_t>(out[0])));
    }
    return -1;
}

/* 0x5170A0 (cdecl, plain ret): weighted pick among count entries. Positive weights are summed into prefix sums (a weight
 * <= 0 adds nothing but its prefix is still stored). Returns -1 when count <= 0 or the total is 0; otherwise draws one value
 * from the AI generator (Step() >> 16, taken modulo the total) and returns values[i] for the first i whose prefix sum is
 * greater than the draw. The original keeps the prefix sums on the stack; the port uses a fixed array, and its only caller
 * passes count 4. */
int32_t CC_CDECL S4R_AIWeightedPick_5170A0(const int32_t *values, const int32_t *weights, int32_t count)
{
    if (count <= 0 || count > 4)
        return -1;
    uint32_t prefix[4] = {0, 0, 0, 0};
    uint32_t total = 0;
    for (int32_t i = 0; i < count; ++i) {
        if (weights[i] > 0)
            total += static_cast<uint32_t>(weights[i]);
        prefix[i] = total;
    }
    if (total == 0)
        return -1;
    const uint32_t draw = (AIRandom().Step() >> 16) % total;
    int32_t i = 0;
    while (i + 1 < count && prefix[i] <= draw)
        ++i;
    return values[i];
}

/* 0x517000 (cdecl, plain ret, eight arguments): builds two four-entry arrays and returns the weighted pick between them.
 * Values are {idx0, idx1, idx2, -1}. Weights are {w0, w1, w2, w3}, where w0, w1 and w2 count only when bit idx0, idx1 or
 * idx2 is set in mask (the shift count is taken modulo 32, as the x86 shl does). w3 is used as it is. */
int32_t CC_CDECL S4R_CAITaskForceDerived_PickFromFour_517000(int32_t idx0, int32_t w0, int32_t idx1, int32_t w1, int32_t idx2, int32_t w2, int32_t w3, uint32_t mask)
{
    const int32_t weights[4] = {
        (mask & (1u << (static_cast<uint32_t>(idx0) & 31u))) ? w0 : 0,
        (mask & (1u << (static_cast<uint32_t>(idx1) & 31u))) ? w1 : 0,
        (mask & (1u << (static_cast<uint32_t>(idx2) & 31u))) ? w2 : 0,
        w3,
    };
    const int32_t values[4] = {idx0, idx1, idx2, -1};
    return S4R_AIWeightedPick_5170A0(values, weights, 4);
}

namespace {

/* the roll threshold of the flag 0x80 gate (0x8072C8, a percentage; the names of the weight tables are from their callers:
   the priests' candidate rolls, indexed by the candidate kind; the fourth entry has no kind index) */
const uint32_t &RollThresholdPercent() { return reinterpret_cast<const uint32_t &>(::game::ai::config::CAIConfigInt::VikingMilitarySpellThorsHammerVar().m_value); }
const int32_t &VikingWeightKind4() { return ::game::ai::config::CAIConfigInt::VikingMilitarySpellChanceDefenceVar().m_value; }
const int32_t &VikingWeightKind5() { return ::game::ai::config::CAIConfigInt::VikingMilitarySpellChanceAttackVar().m_value; }
const int32_t &VikingWeightKind6() { return ::game::ai::config::CAIConfigInt::VikingMilitarySpellChanceSoldierVar().m_value; }
const int32_t &VikingWeightFourthEntry() { return ::game::ai::config::CAIConfigInt::VikingMilitarySpellChanceNoneVar().m_value; }
const int32_t &RomanWeightKind4() { return ::game::ai::config::CAIConfigInt::RomanMilitarySpellChanceDefenceVar().m_value; }
const int32_t &RomanWeightKind5() { return ::game::ai::config::CAIConfigInt::RomanMilitarySpellChanceAttackVar().m_value; }
const int32_t &RomanWeightKind6() { return ::game::ai::config::CAIConfigInt::RomanMilitarySpellChanceSoldierVar().m_value; }
const int32_t &RomanWeightFourthEntry() { return ::game::ai::config::CAIConfigInt::RomanMilitarySpellChanceNoneVar().m_value; }
const int32_t &MayaWeightKind4() { return ::game::ai::config::CAIConfigInt::MayaMilitarySpellChanceDefenceVar().m_value; }
const int32_t &MayaWeightKind5() { return ::game::ai::config::CAIConfigInt::MayaMilitarySpellChanceAttackVar().m_value; }
const int32_t &MayaWeightKind6() { return ::game::ai::config::CAIConfigInt::MayaMilitarySpellChanceSoldierVar().m_value; }
const int32_t &MayaWeightFourthEntry() { return ::game::ai::config::CAIConfigInt::MayaMilitarySpellChanceNoneVar().m_value; }
const int32_t &TrojanWeightKind4() { return ::game::ai::config::CAIConfigInt::TrojanMilitarySpellChanceDefenceVar().m_value; }
const int32_t &TrojanWeightKind6() { return ::game::ai::config::CAIConfigInt::TrojanMilitarySpellChanceSoldierVar().m_value; }
const int32_t &TrojanWeightFourthEntry() { return ::game::ai::config::CAIConfigInt::TrojanMilitarySpellChanceNoneVar().m_value; }

/* the case index of a task force kind: the dword at 0x5F75C0 + 4 * kind (a table of the original's .rdata) */
uint32_t TaskForceCaseOfKind(uint32_t kind) { return GAME_VAR(const uint32_t, uintptr_t(0x005F75C0u) + 4u * kind); }

} /* namespace */

/* 0x5171B0 (stdcall, ret 8; vtable slot 0 of the derived task forces): the candidate roll (slot 12 of the Viking priests; `this` is not read). counts = the
 * first stack argument, flags = the second. Three gates, each with one draw from the AI generator:
 *  - flags bit 0x80: a draw r16 = Step() >> 16 must reach the threshold ((0x8072C8 << 16) / 100, computed as the original
 *    does with a 64-bit multiply by 0x51EB851F), otherwise the result is 7;
 *  - counts.enemy (count) must be positive; when it is below 5, a draw must be below count * 13107, otherwise -1;
 *  - counts.allied, when below 10 (signed), takes a draw that clears flags bit 0x20 when the draw is at least c * 0x1999.
 * Then flags & 0x70 must be set, or the result is -1. Otherwise the result is S4R_CAITaskForceDerived_PickFromFour_517000
 * with indices 4, 5 and 6, weights from 0x807298, 0x807378, 0x8072A8 and the fourth from 0x807288, and mask = flags. */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_5171B0(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags)
{
    util::CRandom &rng = AIRandom();
    uint32_t ebx = flags;
    if (ebx & 0x80u) {
        const uint32_t seed = rng.Step();
        const uint32_t v = RollThresholdPercent();
        const uint32_t hi = static_cast<uint32_t>((static_cast<uint64_t>(0x51EB851Fu) * static_cast<uint32_t>(v << 16)) >> 32);
        if ((seed >> 16) < (hi >> 5))
            return 7;
    }
    const int32_t count = counts.enemy;
    if (count <= 0)
        return -1;
    if (count < 5) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(count) * 13107u)
            return -1;
    }
    const int32_t c = counts.allied;
    if (c < 10) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(c) * 0x1999u)
            ebx &= ~0x20u;
    }
    if ((ebx & 0x70u) == 0)
        return -1;
    return S4R_CAITaskForceDerived_PickFromFour_517000(
        4, VikingWeightKind4(), 5, VikingWeightKind5(), 6,
        VikingWeightKind6(), VikingWeightFourthEntry(), ebx);
}

/* 0x516F40 (stdcall, ret 8; slot 12 of the Roman priests): the candidate roll without the 0x80 gate of 0x5171B0. counts =
 * the first stack argument, flags = the second. Gates: counts.enemy (count) must be positive, and below 5 a draw must be under
 * count * 13107; counts.allied, when below 10 (signed), takes a draw that clears flags bit 0x10 when the draw is at least c * 0x1999.
 * Then flags & 0x70 must be set, or the result is -1. Otherwise the result is S4R_CAITaskForceDerived_PickFromFour_517000 with
 * indices 4, 5 and 6, weights from 0x8072E8, 0x8072D8, 0x807358 and the fourth from 0x8072F8, and mask = flags. */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_516F40(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags)
{
    util::CRandom &rng = AIRandom();
    uint32_t mask = flags;
    const int32_t count = counts.enemy;
    if (count <= 0)
        return -1;
    if (count < 5) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(count) * 13107u)
            return -1;
    }
    const int32_t c = counts.allied;
    if (c < 10) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(c) * 0x1999u)
            mask &= ~0x10u;
    }
    if ((mask & 0x70u) == 0)
        return -1;
    return S4R_CAITaskForceDerived_PickFromFour_517000(
        4, RomanWeightKind4(), 5, RomanWeightKind5(), 6,
        RomanWeightKind6(), RomanWeightFourthEntry(), mask);
}

/* 0x517380 (stdcall, ret 8; slot 12 of the Maya priests): a candidate roll with three
 * gates on counts.enemy (count) must be positive; below 5 a draw must be under count * 13107. enemyNibble3, when below 10
 * (signed), takes a draw that clears flags bit 0x20 when the draw is at least v * 0x1999. allied: at 10 or more nothing;
 * below 5 flags bit 0x40 is cleared; from 5 to 9 a draw clears bit 0x40 when it is at least c * 13107 - 65535 (32-bit).
 * Then flags & 0x70 must be set, or the result is -1. Otherwise the result is S4R_CAITaskForceDerived_PickFromFour_517000
 * with indices 4, 5 and 6, weights from 0x807318, 0x807338, 0x807308 and the fourth from 0x807328, and mask = the flags. */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_517380(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags)
{
    util::CRandom &rng = AIRandom();
    uint32_t mask = flags;
    const int32_t count = counts.enemy;
    if (count <= 0)
        return -1;
    if (count < 5) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(count) * 13107u)
            return -1;
    }
    const int32_t v = counts.enemyNibble3;
    if (v < 10) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(v) * 0x1999u)
            mask &= ~0x20u;
    }
    const int32_t c = counts.allied;
    if (c < 10) {
        if (c < 5) {
            mask &= ~0x40u;
        } else {
            const uint32_t seed = rng.Step();
            if ((seed >> 16) >= static_cast<uint32_t>(c) * 13107u - 65535u)
                mask &= ~0x40u;
        }
    }
    if ((mask & 0x70u) == 0)
        return -1;
    return S4R_CAITaskForceDerived_PickFromFour_517000(
        4, MayaWeightKind4(), 5, MayaWeightKind5(), 6,
        MayaWeightKind6(), MayaWeightFourthEntry(), mask);
}

/* 0x517580 (stdcall, ret 8; slot 12 of the Trojan priests): a candidate roll. counts.enemy
 * (count) must be positive; below 5 a draw must be under count * 13107. When counts.enemyNibble3 equals count, flags bit 0x10 is
 * cleared. When count is below 10, a draw clears flags bit 0x40 when it is at least count * 13107 - 65535 (32-bit).
 * Then flags & 0x70 must be set, or the result is -1. Otherwise the result is S4R_CAITaskForceDerived_PickFromFour_517000
 * with indices 4, 6 and 5, weights from 0x807348, 0x807368, the constant 0 and the fourth from 0x8072B8, and mask = flags. */
int32_t CC_STDCALL S4R_CAITaskForceDerived_Pick_517580(const game::ai::taskforce::CAINearbyCounts &counts, uint32_t flags)
{
    util::CRandom &rng = AIRandom();
    uint32_t mask = flags;
    const int32_t count = counts.enemy;
    if (count <= 0)
        return -1;
    if (count < 5) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(count) * 13107u)
            return -1;
    }
    const int32_t v = counts.enemyNibble3;
    if (count == v)
        mask &= ~0x10u;
    if (count < 10) {
        const uint32_t seed = rng.Step();
        if ((seed >> 16) >= static_cast<uint32_t>(count) * 13107u - 65535u)
            mask &= ~0x40u;
    }
    if ((mask & 0x70u) == 0)
        return -1;
    return S4R_CAITaskForceDerived_PickFromFour_517000(
        4, TrojanWeightKind4(), 6, TrojanWeightKind6(), 5, 0,
        TrojanWeightFourthEntry(), mask);
}

namespace {

uint32_t AllocateTaskForceBlock(uint32_t size) { return msvc6::OperatorNewAddress(size); }

void StoreVTable(uint32_t object, uint32_t vtable) { *reinterpret_cast<uint32_t *>(uintptr_t(object)) = vtable; }

/* the constructor 0x514690 (thiscall, four arguments, ret 0x10): returns eax */
uint32_t ConstructTaskForce(uint32_t object, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(S4R_CAITaskForce_Construct(
        reinterpret_cast<game::ai::taskforce::CAITaskForce *>(uintptr_t(object)), a, static_cast<int32_t>(b), static_cast<int32_t>(c), d)));
}

} /* namespace */

uint32_t game::ai::taskforce::CAITaskForce::CreateForPlayer(uint32_t player, uint32_t kind)
{
    if (ResetFlag() == 0u) {
        return 0;
    }
    if (static_cast<int32_t>(player) > 8 || static_cast<int32_t>(player) < 1) {
        return 0;
    }
    const uint32_t race = static_cast<uint32_t>(S4R_CPlayerManager_Race(player));
    const uint32_t caseIndex = TaskForceCaseOfKind(kind) - 1u;
    if (caseIndex > 7u) {
        return 0;
    }
    uint32_t object = 0;
    switch (caseIndex) {
    case 0:
        object = AllocateTaskForceBlock(0x50u);
        if (object == 0) {
            return 0;
        }
        ConstructTaskForce(object, player, 1u, 1u, 0x80000000u);
        StoreVTable(object, 0x005F6958u);
        return object;
    case 1:
        object = AllocateTaskForceBlock(0x70u);
        if (object == 0) {
            return 0;
        }
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(reinterpret_cast<game::ai::taskforce::CAITaskForceSquad *>(uintptr_t(object))->Construct(player, static_cast<int32_t>(kind), 0u)));
    case 2:
        return game::ai::taskforce::CAITaskForcePriests::CreateByRace(race, player, kind, 0u);
    case 3:
        object = AllocateTaskForceBlock(0x60u);
        if (object == 0) {
            return 0;
        }
        ConstructTaskForce(object, player, 4u, kind, 0u);
        StoreVTable(object, 0x005F7708u);
        return object;
    case 4:
        object = AllocateTaskForceBlock(0x60u);
        if (object == 0) {
            return 0;
        }
        ConstructTaskForce(object, player, 5u, kind, 0u);
        StoreVTable(object, 0x005F76D4u);
        return object;
    case 5:
        object = AllocateTaskForceBlock(0x60u);
        if (object == 0) {
            return 0;
        }
        ConstructTaskForce(object, player, 6u, 0xBu, 0u);
        StoreVTable(object, 0x005F76A0u);
        return object;
    case 6:
        object = AllocateTaskForceBlock(0x60u);
        if (object == 0) {
            return 0;
        }
        ConstructTaskForce(object, player, 7u, 0xCu, 0u);
        StoreVTable(object, 0x005F766Cu);
        return object;
    default:
        object = AllocateTaskForceBlock(0x60u);
        if (object == 0) {
            return 0;
        }
        ConstructTaskForce(object, player, 8u, 0xDu, 0u);
        StoreVTable(object, 0x005F7638u);
        return object;
    }
}

uint32_t CC_CDECL S4R_CAITaskForce_CreateForPlayer515060(uint32_t player, uint32_t kind)
{
    const uint32_t result = game::ai::taskforce::CAITaskForce::CreateForPlayer(player, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

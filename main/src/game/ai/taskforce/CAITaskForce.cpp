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
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/CGameSettings.hpp"
#include "game/net/CNetGame.hpp"
#include "util/Traces.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/CPlayerManager.hpp"
#include "game/ai/taskforce/CAITaskForceDerived.hpp"
#include "game/ai/taskforce/CAITaskForcePriests.hpp"
#include "game/ai/taskforce/CAITaskForceReservoir.hpp"
#include "game/ai/taskforce/CAITaskForceSquad.hpp"
#include "game/ai/taskforce/CAITaskForceDarkGardeners.hpp"
#include "game/ai/taskforce/CAITaskForceShamans.hpp"
#include "game/ai/taskforce/CAITaskForceManakopters.hpp"
#include "game/ai/taskforce/CTaskForceWarMachines.hpp"
#include "game/ai/taskforce/CTaskForceWarShips.hpp"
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
        oldOwner->RemoveChild(member);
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
CAITaskForce::~CAITaskForce() {
    DtorBody();
}

/* the body is qualified: it may run while the vptr is still the derived one (see the header) */
void CAITaskForce::DtorBody() {
    CAITaskForce::UnlinkPartner();
    if (owner)
        owner->RemoveTaskForce(this);
    CAITaskForce::ClearChildren();
    UnlinkGlobal(this);
}

/* 0x514700 (slot 2, thiscall, one argument, ret 4): the destructor body, then the object is freed when bit 0 is set */
CAITaskForce *CAITaskForce::ScalarDtor(uint32_t flags) {
    /* the virtual destructor: the most derived one runs its body, then the base destructor runs DtorBody */
    this->~CAITaskForce();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x514750 (slot 3, ret 0): this->vtable[2](1), the scalar destructor that frees the object (the caller checks for null) */
void CAITaskForce::Delete() {
    ScalarDtor(1);
}

/* 0x5167D0 (thiscall, one stack argument, ret 4): sets the state byte to the argument, and when it changes stamps the time */
void CAITaskForce::SetState(uint32_t v) {
    if (static_cast<uint32_t>(state) != v) {
        state = static_cast<uint8_t>(v);
        stateStamp = game::ai::CAIMain::GameTick();
    }
}

/* 0x514760 (thiscall, one stack argument, ret 4): see the header. The list of a subtype is read from CAIMain's squad type table. */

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
bool CAITaskForce::Assign(uint32_t kind, uint32_t id, uint32_t bits) {
    (void)kind;
    (void)id;
    (void)bits;
    return false;
}

/* 0x50CB10 (slot 9, ret 4): the base answer, true */
bool CAITaskForce::IsAddEntityOk(uint32_t entity) {
    (void)entity;
    return true;
}

/* 0x50CAF0 (slot 4, ret 4): the base answer, -1 (the argument is not read) */
int32_t CAITaskForce::KindCount(uint32_t kind) {
    (void)kind;
    return -1;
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
            node->StepState();  /* slot 10: a virtual call */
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
    uint32_t result = self->CAITaskForce::RemoveChild(member);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x5147B0 (slot 5) */
uint32_t CC_THISCALL S4R_CAITaskForce_AddChild(CAITaskForce *self, game::ai::taskforce::CAITaskForceMember *member, uint32_t mode) {
    uint32_t result = self->CAITaskForce::AddChild(member, mode);
    S4R_NO_TAIL_JUMP();
    return result;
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
    self->CAITaskForce::ClearChildren();
    S4R_NO_TAIL_JUMP();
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


namespace game::ai::taskforce {

/* 0x514A90 (slot 0, the base load): clears the child list through the virtual ClearChildren (slot 7), then reads the state
 * bytes at +0x34..+0x37 (one byte each, from the low byte of a dword), the dwords at +0x38..+0x4C, and the member count. For each
 * member id, the id is added again with mode 2 (AddCandidate) when the object has the flag 0x3000000 (0x5082F0).
 * Tags 0xA59E0100, 0xA59E0102, 0xA59E0103 and 0xA59E0101. */
namespace {
const uint32_t kTagBaseBegin = 0xA59E0100;
const uint32_t kTagBaseState = 0xA59E0102;
const uint32_t kTagBaseMembers = 0xA59E0103;
const uint32_t kTagBaseEnd = 0xA59E0101;
} /* namespace */

void CAITaskForce::Load(io::stream::CMemStream &stream)
{
    ClearChildren();
    stream.ReadDwordExpect(kTagBaseBegin);
    stream.ReadIndex(1, 1);
    stream.ReadDwordExpect(kTagBaseState);
    stateCountdown = static_cast<uint8_t>(stream.ReadDword());
    subState = static_cast<uint8_t>(stream.ReadDword());
    resumeSubState = static_cast<uint8_t>(stream.ReadDword());
    state = static_cast<uint8_t>(stream.ReadDword());
    flags = stream.ReadDword();
    objectId = stream.ReadDword();
    objectDword = stream.ReadDword();
    flagsStamp = stream.ReadDword();
    stateStamp = stream.ReadDword();
    waitTime = stream.ReadDword();
    stream.ReadDwordExpect(kTagBaseMembers);
    /* signed, as the original (test eax, eax; jle skips the loop for zero and negative counts) */
    int32_t count = static_cast<int32_t>(stream.ReadDword());
    for (int32_t i = 0; i < count; ++i) {
        uint32_t id = stream.ReadDword();
        if (S4R_AIObjectTable_Flag24Or25(id) != 0)
            AddCandidate(id, 2);
    }
    stream.ReadDwordExpect(kTagBaseEnd);
}

/* 0x514B70 (slot 1, the base save): the same fields, then the child count and the member ids (uint16 at the head of each member) */
void CAITaskForce::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBaseBegin);
    stream << 1;
    stream.WriteTag(kTagBaseState);
    stream << stateCountdown;
    stream << subState;
    stream << resumeSubState;
    stream << state;
    stream << flags;
    stream << objectId;
    stream << objectDword;
    stream << flagsStamp;
    stream << stateStamp;
    stream << waitTime;
    stream.WriteTag(kTagBaseMembers);
    stream << static_cast<uint32_t>(childCount);
    CAITaskForceMember *member = childHead;
    while (member != 0) {
        stream << member->id;
        member = member->next;
    }
    stream.WriteTag(kTagBaseEnd);
}

} /* namespace game::ai::taskforce */

void CC_STDCALL S4R_CAITaskForceBase_Load(game::ai::taskforce::CAITaskForce *self, io::stream::CMemStream &stream)
{
    self->CAITaskForce::Load(stream);
    S4R_NO_TAIL_JUMP();
}

void CC_STDCALL S4R_CAITaskForceBase_Save(game::ai::taskforce::CAITaskForce *self, io::stream::CMemStream &stream)
{
    self->CAITaskForce::Save(stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x50CB00 (slot 8, ret 0xC) */
uint32_t CC_THISCALL S4R_CAITaskForce_Slot8(game::ai::taskforce::CAITaskForce *self, uint32_t a, uint32_t b, uint32_t c) { return self->CAITaskForce::Assign(a, b, c); }

/* 0x50CB10 (slot 9, ret 4) */
uint32_t CC_THISCALL S4R_CAITaskForce_Slot9(game::ai::taskforce::CAITaskForce *self, uint32_t a) { return self->CAITaskForce::IsAddEntityOk(a); }


namespace {

/* the object block of a task force: the game's operator new (0x5B0242); null when the allocation fails */
void *AllocateBlock(uint32_t size)
{
    return reinterpret_cast<void *>(static_cast<uintptr_t>(msvc6::OperatorNewAddress(size)));
}

uint32_t AddressOf(const void *object)
{
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(object));
}

/* the case index of a task force kind (CAIMain's squad type table) */
uint32_t TaskForceCaseOfKind(uint32_t kind)
{
    return game::ai::CAIMain::SquadTypeTable()[kind];
}

} /* namespace */

namespace game::ai::taskforce {

/* 0x515060 (cdecl, a player and a kind index; returns eax): the factory. Every block is allocated, then the concrete class is
 * placed in it (its C++ vptr is the original's store), then the base constructor runs with the case's arguments. */
uint32_t CAITaskForce::CreateForPlayer(uint32_t player, uint32_t kind)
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
    switch (caseIndex) {
    case 0: {
        void *block = AllocateBlock(0x50u);
        if (block == nullptr) {
            return 0;
        }
        CAITaskForceReservoir *reservoir = ::new (block) CAITaskForceReservoir();
        reservoir->Construct(player, 1, 1, 0x80000000u);
        return AddressOf(reservoir);
    }
    case 1: {
        void *block = AllocateBlock(0x70u);
        if (block == nullptr) {
            return 0;
        }
        CAITaskForceSquad *squad = ::new (block) CAITaskForceSquad();
        squad->Construct(player, static_cast<int32_t>(kind), 0u);
        return AddressOf(squad);
    }
    case 2:
        return CAITaskForcePriests::CreateByRace(race, player, kind, 0u);
    case 3: {
        void *block = AllocateBlock(0x60u);
        if (block == nullptr) {
            return 0;
        }
        CTaskForceWarMachines *machines = ::new (block) CTaskForceWarMachines();
        machines->Construct(player, 4, static_cast<int32_t>(kind), 0u);
        return AddressOf(machines);
    }
    case 4: {
        void *block = AllocateBlock(0x60u);
        if (block == nullptr) {
            return 0;
        }
        CTaskForceWarShips *ships = ::new (block) CTaskForceWarShips();
        ships->Construct(player, 5, static_cast<int32_t>(kind), 0u);
        return AddressOf(ships);
    }
    case 5: {
        void *block = AllocateBlock(0x60u);
        if (block == nullptr) {
            return 0;
        }
        CAITaskForceDarkGardeners *gardeners = ::new (block) CAITaskForceDarkGardeners();
        gardeners->Construct(player, 6, 0xBu, 0u);
        return AddressOf(gardeners);
    }
    case 6: {
        void *block = AllocateBlock(0x60u);
        if (block == nullptr) {
            return 0;
        }
        CAITaskForceShamans *shamans = ::new (block) CAITaskForceShamans();
        shamans->Construct(player, 7, 0xCu, 0u);
        return AddressOf(shamans);
    }
    default: {
        void *block = AllocateBlock(0x60u);
        if (block == nullptr) {
            return 0;
        }
        CAITaskForceManakopters *manakopters = ::new (block) CAITaskForceManakopters();
        manakopters->Construct(player, 8, 0xDu, 0u);
        return AddressOf(manakopters);
    }
    }
}

} /* namespace game::ai::taskforce */

uint32_t CC_CDECL S4R_CAITaskForce_CreateForPlayer515060(uint32_t player, uint32_t kind)
{
    const uint32_t result = game::ai::taskforce::CAITaskForce::CreateForPlayer(player, kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

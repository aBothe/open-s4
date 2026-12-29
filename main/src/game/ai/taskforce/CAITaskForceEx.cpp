/**
 * @file CAITaskForceEx.cpp
 * @brief CAITaskForceEx (namespace game::ai::taskforce): the task force with a position and three targets
 */
#include "s4.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIMaskTables.hpp"
#include "io/stream/CMemStream.hpp"
#include "TestSwitches.hpp"

namespace {
/* the 0x58-byte result that AStarTiling::FindPath fills, as the route reads it: the count at +0xC, the ring index at +0x10 and
   the ring of 16 dwords at +0x14 (FindPath keeps the index in 0..15). The bytes not read by the route are not named. */
struct RouteResult {
    uint32_t minusOne;   /* +0x00: -1 at the start of the search */
    uint32_t cost;       /* +0x04 */
    uint32_t visits;     /* +0x08 */
    uint32_t count;      /* +0x0C: the number of path entries (0 .. 16) */
    uint32_t index;      /* +0x10: the ring index of the last entry (0 .. 15) */
    uint32_t ring[16];   /* +0x14: the path entries */
    uint8_t  flag;       /* +0x54 */
    uint8_t  pad[3];
};
static_assert(sizeof(RouteResult) == 0x58, "the FindPath result is 0x58 bytes");
} /* namespace */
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


} /* namespace */

namespace game::ai::taskforce {

/* 0x515C40 (thiscall, ret 0): pops the first queued target. */
void CAITaskForceEx::PopTarget() {
    target[0] = target[1];
    target[1] = target[2];
    target[2] = -1;
}

/* 0x516260 (slot 10): the sub-state step of the Ex classes; the squad's RunSubState (CAITaskForceSquad.cpp) is this body. */
void CAITaskForceEx::StepState() {
    RunSubState();
}

/* 0x516080 (thiscall, no arguments, ret 0; bool): the route. The listing: ClearTargets and ResolveTarget first; the child list's
   first member gives the id; the object's packed position is the start; FindPath runs with the goal position50, the result buffer
   and (flags & 0xF) | 0x80. The copy walks the ring backwards from the index; three entries at most go to target[0..2]. */
bool CAITaskForceEx::Route() {
    ClearTargets();
    if (!ResolveTarget())
        return false;
    CAITaskForceMember *member = childHead;
    if (member == nullptr)
        return false;
    const game::map::MapPosition start = game::ai::ObjectPackedPosition(member->id);
    const uint32_t flagBits = (static_cast<uint32_t>(flags) & 0xFu) | 0x80u;
    RouteResult result{};
    if (game::astar::AStarTiling::FindPath(start, game::map::MapPosition(position50),
                                           reinterpret_cast<uint8_t *>(&result), flagBits) == 0)
        return false;
    int32_t count = static_cast<int32_t>(result.count);
    uint32_t index = result.index;
    uint32_t k = 0;
    if (count > 0) {
        do {
            const int32_t value = static_cast<int32_t>(result.ring[index]);
            if (count > 0) {
                --count;
                index = (index - 1u) & 0xFu;
            }
            target[k] = value;
            ++k;
        } while (k < 3u && count > 0);
    }
    return true;
}

void CAITaskForceEx::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagFieldsBegin);
    stream.ReadIndex(1, 1);
    CAITaskForce::Load(stream);
    stream.ReadDwordExpect(kTagFieldsBase);
    position50 = stream.ReadDword();
    stream.ReadIndex(0xC, 0xC);
    stream.Read(target, 0xC);
    stream.ReadDwordExpect(kTagFieldsEnd);
}


void CAITaskForceEx::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagFieldsBegin);
    stream << 1;
    CAITaskForce::Save(stream);
    stream.WriteTag(kTagFieldsBase);
    stream << static_cast<uint32_t>(position50);
    stream << 0xC;
    stream.WriteBytes(target, 0xC);
    stream.WriteTag(kTagFieldsEnd);
}


/* 0x517A20 (thiscall, three stack arguments, ret 0xC; returns a bool): the kind assignment (see the header). */
bool CAITaskForceEx::AssignKind(uint32_t kind, uint32_t id, uint32_t bits) {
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
bool CAITaskForceEx::AssignKindTable(uint32_t kind, uint32_t id, uint32_t bits) {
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
        if (!ScanPath()) {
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

void CAITaskForceEx::ClearTargets()
{
    S4R_TestSwitchAI(); /* test builds only (TestSwitches.hpp): S4REBUILD_SELFTEST=aidiff or probe, once */
    this->target[0] = -1;
    this->target[1] = -1;
    this->target[2] = -1;
}

void CAITaskForceEx::PostFlagAtTarget(uint32_t flag)
{
    game::ai::taskforce::CAITaskForceMember *head = this->childHead;
    if (head == nullptr)
        return;
    const int32_t target = this->target[0];
    if (target <= 0)
        return;
    const uint32_t id = head->id;
    const uint32_t x = static_cast<uint32_t>(target) & 0xFFFFu;
    const uint32_t y = static_cast<uint32_t>(target >> 16);
    S4R_AIObjectTable_PostPlaceEvent(id, x, y, flag);
}

int32_t CAITaskForceEx::RouteToTarget(int32_t targetId)
{
    if (targetId <= 0)
        return -1;
    const int32_t kind = static_cast<int32_t>(HeadCell());
    if (kind <= 0)
        return -1;
    const uint32_t packed = S4R_AIObjectTable_Dword4C_508AB0(static_cast<uint32_t>(targetId));
    const int32_t result = S4R_AIMapCell_NearestKind_508D50(kind, static_cast<int32_t>(packed & 0xFFFFu), static_cast<int32_t>(packed) >> 16, 0xF);
    return result;
}

uint32_t CAITaskForceEx::HeadCell()
{
    game::ai::taskforce::CAITaskForceMember *head = this->childHead;
    if (head == nullptr)
        return 0;
    const uint32_t id = head->id;
    const uint32_t packed = S4R_AIObjectTable_PackedPosition(id);
    const uint32_t x = packed & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint32_t cell = static_cast<uint32_t>(y * static_cast<int32_t>(game::map::CellStride()) + static_cast<int32_t>(x));
    return S4R_AIMapCell_RecordLowFromB(cell);
}

void CAITaskForceEx::SubStep()
{
    const int32_t count = static_cast<int32_t>(this->objectId);
    if (count <= 0)
        return;
    const uint32_t headValue = HeadCell();
    const int32_t current = this->position50;
    uint32_t currentValue = 0;
    if (current > 0) {
        const uint32_t cell = static_cast<uint32_t>((current >> 16) * static_cast<int32_t>(game::map::CellStride()) + (current & 0xFFFF));
        currentValue = S4R_AIMapCell_RecordLowFromB(cell);
    }
    if (headValue == currentValue)
        return;
    const int32_t route = RouteToTarget(count);
    /* slot 11 (0x2C): SetCurrent (0x516130) */
    SetCurrent(route);
}

bool CAITaskForceEx::SetCurrent(int32_t value)
{
    this->position50 = value;
    ClearTargets();
    return true;
}

bool CAITaskForceEx::ResolveTarget()
{
    if ((this->flags & 0x2000) == 0)
        return true;
    int32_t current = this->position50;
    if (current < 0) {
        current = static_cast<int32_t>(this->objectId);
        this->position50 = current;
    }
    if (current < 0)
        return false;
    const int32_t stride = static_cast<int32_t>(game::map::CellStride());
    const uint32_t cell = static_cast<uint32_t>(current >> 16) * static_cast<uint32_t>(stride) + (static_cast<uint32_t>(current) & 0xFFFF);
    if (S4R_AIMapCell_FlagBit0(cell) == 0)
        return true;
    const int32_t target = static_cast<int32_t>(this->objectId);
    int32_t y = target >> 16;
    int32_t x = target & 0xFFFF;
    const int32_t dist = S4R_AIMapCell_FindUnflaggedOffset_509370(&x, &y);
    if (dist >= 0 && dist < 16) {
        this->position50 = (y << 16) + x;
        return true;
    }
    this->position50 = target;
    return false;
}

bool CAITaskForceEx::ScanPath()
{
    this->SetCurrent(-1);
    game::ai::taskforce::CAITaskForceMember *member = this->childHead;
    if (member == nullptr)
        return false;
    const game::map::MapPosition goal = game::ai::ObjectPackedPosition(member->id);
    const uint32_t start = this->objectId;
    const uint32_t flags = (this->flags & 0xFu) | 0xA0u;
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
    this->SetCurrent(static_cast<int32_t>(cur));
    return true;
}

} /* namespace game::ai::taskforce */

/* hook entry points */
game::ai::taskforce::CAITaskForce *CC_THISCALL S4R_CAITaskForceEx_ScalarDtor(game::ai::taskforce::CAITaskForce *self, uint32_t flags) {
    game::ai::taskforce::CAITaskForce *r = self->ScalarDtor(flags);
    /* not a tail call: keeps the ret 4 of this slot visible to tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/* 0x516080 (thiscall, ret 0; bool) */
bool CC_THISCALL S4R_CAITaskForceEx_Route_516080(game::ai::taskforce::CAITaskForceEx *self) {
    bool r = self->Route();
    /* not a tail call: keeps the ret 0 of this function visible to tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x515C40 (thiscall, ret 0) */
void CC_THISCALL S4R_CAITaskForceEx_PopTarget(game::ai::taskforce::CAITaskForceEx *self) {
    self->PopTarget();
    S4R_NO_TAIL_JUMP();
}

/* 0x517A20 (thiscall, ret 0xC; bool) */
uint8_t CC_THISCALL S4R_CAITaskForce_AssignKind_517A20(game::ai::taskforce::CAITaskForceEx *self, uint32_t kind, uint32_t id, uint32_t bits) {
    const bool r = self->AssignKind(kind, id, bits);
    /* not a tail call: a jump at the end would hide this slot's ret 0xC from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/* 0x517C10 (thiscall, ret 0xC; bool) */
uint8_t CC_THISCALL S4R_CAITaskForce_AssignKindTable_517C10(game::ai::taskforce::CAITaskForceEx *self, uint32_t kind, uint32_t id, uint32_t bits) {
    const bool r = self->AssignKindTable(kind, id, bits);
    __asm__ __volatile__("" ::: "memory");
    return r;
}


void CC_STDCALL S4R_TaskForceFields_Load(game::ai::taskforce::CAITaskForceEx *self, io::stream::CMemStream &stream)
{
    self->CAITaskForceEx::Load(stream);
}

void CC_STDCALL S4R_TaskForceFields_Save(game::ai::taskforce::CAITaskForceEx *self, io::stream::CMemStream &stream)
{
    self->CAITaskForceEx::Save(stream);
}

void CC_THISCALL S4R_CAITaskForceDerived_ClearTargets_515C30(game::ai::taskforce::CAITaskForceEx *self)
{
    self->ClearTargets();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CAITaskForceDerived_PostFlagAtTarget_517720(game::ai::taskforce::CAITaskForceEx *self, uint32_t flag)
{
    self->PostFlagAtTarget(flag);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CAITaskForceDerived_Route_517750(game::ai::taskforce::CAITaskForceEx *self, int32_t targetId)
{
    const int32_t r = self->RouteToTarget(targetId);
    S4R_NO_TAIL_JUMP();
    return r;
}

uint32_t CC_THISCALL S4R_CAITaskForceDerived_HeadCell_5177A0(game::ai::taskforce::CAITaskForceEx *self)
{
    const uint32_t r = self->HeadCell();
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CAITaskForceDerived_SubStep_5177D0(game::ai::taskforce::CAITaskForceEx *self)
{
    self->SubStep();
    S4R_NO_TAIL_JUMP();
}

bool CC_THISCALL S4R_CAITaskForceDerived_SetCurrent_516130(game::ai::taskforce::CAITaskForceEx *self, int32_t value)
{
    const bool r = self->SetCurrent(value);
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CAITaskForceDerived_ResolveTarget_515FD0(game::ai::taskforce::CAITaskForceEx *self)
{
    const bool r = self->ResolveTarget();
    S4R_NO_TAIL_JUMP();
    return r;
}

bool CC_THISCALL S4R_CAITaskForceDerived_ScanPath_515C60(game::ai::taskforce::CAITaskForceEx *self)
{
    const bool r = self->ScanPath();
    S4R_NO_TAIL_JUMP();
    return r;
}


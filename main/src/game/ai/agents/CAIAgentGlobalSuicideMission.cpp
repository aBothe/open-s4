/**
 * @file CAIAgentGlobalSuicideMission.cpp
 * @brief CAIAgentGlobalSuicideMission
 * @details
 *   `src/game/ai/CAIAgentGlobalSuicideMission.cpp` (with `CAIAgentGlobalSuicideMission.hpp`)
 *   the global suicide mission agent (vtable 0x5F6940), a sub-object of the owner at +0x214, built inline by the owner's constructor 0x512650 (original, name "global suicide"). Rebuilt: the deleting destructor (0x50CAC0), the body (0x50CAE0), Load (slot 3, 0x506BE0: the tags and the base's part, no field of its own) and Save (slot 4, 0x506C20). The tick (slot 1, 0x506A00) and its nested search FindTarget (0x506930: the nearest target of a kind around a cell, the id chain at +0x2A) are rebuilt. The tick reads the owner's target record at +0x23C (its flags +0x38, id +0x3C, time +0x44; its vtable slot 8 is called). Original, the boundary: the owner-side calls 0x514A30 (the record's position), 0x5149F0, 0x508360, 0x508AB0, 0x51DA40 (the search with the mask 0x807724), 0x5080F0 (the cell value), 0x5080A0 (distance), 0x426020 (the id of the first object for the kind and x, a method of the object 0x6E4F80; its meaning is not checked), 0x508400's table (0x738A4C, read by the search), and the record's slot 8. Checked (2026-12-10): build; checkrets (1212 hooks, 0 mismatches); the Romans 1 seed trace identical with the two hooks left out (84 of 84 lines, 60 s of play, tick 840); a temporary hit log (removed) showed the tick running once in Romans 1 and once in Mayans 1 (60 s each), both times with the owner's count (+0x248) at 0. So the body (count above 0), FindTarget and the notify are NOT reached in these runs; the mutation check was not run, because the seed cannot see a path that does not run. Menu run into Romans 1: 1212 of 1212 installed, roman01.map loaded, no exception line; random-map.ps1 went through. The Save ran twice in the save test, the Load once in the load test of `saveatk` (rebuilt and original runs, see CAIAgentAttack).
 */

/*
 * CAIAgentGlobalSuicideMission.cpp - CAIAgentGlobalSuicideMission (CAIAgentGlobalSuicideMission.hpp), the global suicide
 * mission agent (vtable 0x5F6940). Rebuilt: the deleting destructor (0x50CAC0), the body (0x50CAE0, a jump to the base
 * body), Load (slot 3, 0x506BE0), Save (slot 4, 0x506C20), the tick (slot 1, 0x506A00) and its nested search
 * FindTarget (0x506930, the nearest target of a kind around a cell). The constructor is inline in the owner's
 * constructor (0x50CA5D, original).
 *
 * The owner-side calls stay original (the FUN_ macros below). The owner is the player's AI object, read by offset; the
 * sub-object at owner+0x23C (a target record, SAIGlobalSuicideTarget) has its own vtable, and its slot 8 is called.
 */
#include "s4.h"
#include "game/map/MapPosition.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIStreamCalls.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentGlobalSuicideMission.hpp"
#include "game/CBuildingLists.hpp"
#include "game/map/CellIndex.hpp"
#include "game/CObjectList.hpp"

using game::ai::agents::CAIAgent;
using game::ai::agents::CAIAgentGlobalSuicideMission;
using game::ai::stream::StreamReadIndex;
using game::ai::stream::StreamReadDwordExpect;
using game::ai::stream::StreamWriteDword;
using game::ai::stream::StreamWriteTag;

/* the tags of the part (the original's values; the part has no field of its own) */
#define AI_GSUICIDE_TAG_BEGIN  0xA59F8000u   /* before the one-value index */
#define AI_GSUICIDE_TAG_MID    0xA59F8002u   /* after the base's part */
#define AI_GSUICIDE_TAG_END    0xA59F8001u   /* the end of the part */

/* the owner's fields (the player's AI object; read by offset here) */
/* AI_OWNER_PLAYER_INDEX (0x0C, the player index: the table index of AI_SEARCH_MASK_TABLE) and AI_SEARCH_MASK_TABLE
   (0x807724, a dword per player: the search's mask, the second argument of 0x51DA40) are in AIConstants.hpp */
#define AI_OWNER_TARGET_COUNT    0x248   /* the count of the mission (the tick does nothing when it is not positive) */
#define AI_OWNER_TARGET          0x23C   /* the target record (SAIGlobalSuicideTarget) */


/* the original's functions called by the rebuilt code (not rebuilt; the stack order of the call is the order here) */
#define FUN_005080A0_Dist        ((int32_t (CC_CDECL *)(int32_t dx, int32_t dy))0x005080A0)
#define FUN_00508AB0_Pos         ((uint32_t (CC_CDECL *)(uint32_t id))0x00508AB0)   /* packed position: x low word, y high word */
#define FUN_00508360_Check       ((uint8_t (CC_CDECL *)(uint32_t id, uint32_t arg))0x00508360)
#define FUN_0051DA40_Search      ((uint8_t (CC_CDECL *)(int32_t *out, int32_t x, int32_t y, int32_t range, uint32_t mask))0x0051DA40)
#define FUN_005149F0_Flag        ((uint8_t (CC_THISCALL *)(void *obj, uint32_t arg))0x005149F0)
#define FUN_00514A30_Position    ((void (CC_THISCALL *)(void *obj, int32_t *x, int32_t *y))0x00514A30)

namespace game::ai::agents {
/* the target record at the owner's +0x23C (not an agent): its vtable (slot 8 is called by the tick), the flags word at +0x38
   (masked with 0xFF0 and tested for 0x40, bit 0x4000000 too), the target id at +0x3C and the time of the last change at +0x44.
   The rest is not read by the rebuilt code. */
struct SAIGlobalSuicideTarget {
    const void     *vtable;          /* +0x00 */
    uint8_t         reserved04[0x34];/* +0x04 to +0x37: not read here */
    uint32_t        flags;           /* +0x38 */
    uint32_t        id;              /* +0x3C */
    uint32_t        reserved40;      /* +0x40: not read here */
    uint32_t        lastTime;        /* +0x44: the time of the last change (the call waits 1000 ticks after it) */
};
}

static_assert(offsetof(game::ai::agents::SAIGlobalSuicideTarget, vtable) == 0x00, "SAIGlobalSuicideTarget layout");
static_assert(offsetof(game::ai::agents::SAIGlobalSuicideTarget, flags) == 0x38, "SAIGlobalSuicideTarget layout");
static_assert(offsetof(game::ai::agents::SAIGlobalSuicideTarget, id) == 0x3C, "SAIGlobalSuicideTarget layout");
static_assert(offsetof(game::ai::agents::SAIGlobalSuicideTarget, lastTime) == 0x44, "SAIGlobalSuicideTarget layout");

using game::ai::agents::SAIGlobalSuicideTarget;

/* a field of an object at a byte offset (the owner is not a rebuilt type) */
template <typename T>
static T &AIField(void *base, uint32_t offset)
{
    return *reinterpret_cast<T *>(static_cast<uint8_t *>(base) + offset);
}

/* the vtable slot 8 of an object (the original's virtual call with three arguments) */
#define AI_CALL_SLOT8(obj, a, b, c) \
    ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))VFUNC(obj, 8))((obj), (a), (b), (c))

namespace game::ai::agents {
/* 0x50CAE0 (ret 0): the body. The original jumps to the base body (0x5030F0). */
void CAIAgentGlobalSuicideMission::DtorBody()
{
    CAIAgent::DtorBody();
}

/* 0x50CAC0 (ret 4): the deleting destructor (slot 0): the body, then the free (0x5AFEF6) when the flag's bit 0 is set. */
CAIAgentGlobalSuicideMission *CAIAgentGlobalSuicideMission::DeletingDtor(uint32_t flags)
{
    DtorBody();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* 0x506BE0 (ret 8): slot 3, the load (stdcall: the agent, the stream). The tag 0xA59F8000, the index (1, min 1, max 1),
   the base's part (0x503110), the tag 0xA59F8002 and the tag 0xA59F8001. */
void CAIAgentGlobalSuicideMission::Load(void *stream)
{
    StreamReadDwordExpect(stream, AI_GSUICIDE_TAG_BEGIN);
    StreamReadIndex(stream, 1, 1);
    CAIAgent::Load(stream);
    StreamReadDwordExpect(stream, AI_GSUICIDE_TAG_MID);
    StreamReadDwordExpect(stream, AI_GSUICIDE_TAG_END);
}

/* 0x506C20 (ret 8): slot 4, the save (stdcall: the agent, the stream). The tag 0xA59F8000, the value 1, the base's part
   (0x503160), the tag 0xA59F8002 and the tag 0xA59F8001. */
void CAIAgentGlobalSuicideMission::Save(void *stream)
{
    StreamWriteTag(stream, AI_GSUICIDE_TAG_BEGIN);
    StreamWriteDword(stream, 1);
    CAIAgent::Save(stream);
    StreamWriteTag(stream, AI_GSUICIDE_TAG_MID);
    StreamWriteTag(stream, AI_GSUICIDE_TAG_END);
}
} /* namespace game::ai::agents */

/* 0x506930 (ret 0, cdecl, four arguments: the flag (unused by the original), the kind, x and y): the nearest target of the
   kind around the cell (x, y). The cell's value (0x5080F0) is the reference; the search 0x426020 gives the first object of
   the kind in the column x, and the objects are walked by their id chain (the word at +0x2A of each, 0 at the end). An
   object is a candidate when its flag (+0x14) has bit 0x2000000 and the value of its own cell equals the reference; the
   candidate nearest to (x, y) (0x5080A0, below the best so far, starting at 0x4000) is the result. The result is 0 when
   nothing is found. */
uint32_t CC_CDECL S4R_CAIAgentGlobalSuicideMission_FindTarget(uint32_t flag, uint32_t kind, int32_t x, int32_t y)
{
    (void)flag;
    uint32_t reference = game::ai::MapCellRecordLow(game::map::GridIndex(x, y));
    uint32_t bestId = 0;
    int32_t bestDist = 0x4000;
    uint32_t id = S4R_CBuildingLists_FirstObject(&game::simulation::CBuildingLists::Instance(), static_cast<int>(kind), static_cast<int>(x));
    if (id == 0)
        return 0;
    do {
        /* the object of the id (the table at 0x738A4C) and its packed position at +0x4C */
        uint8_t *obj = reinterpret_cast<uint8_t *>(game::simulation::CObjectList::Instance()[id]);
        uint32_t packed = AIField<uint32_t>(obj, 0x4C);
        int32_t x2 = static_cast<int32_t>(packed & 0xFFFF);
        int32_t y2 = static_cast<int32_t>(packed) >> 16;
        uint32_t cell = game::ai::MapCellRecordLow(game::map::FineIndex(game::map::MapPosition(static_cast<int>(packed))));
        if ((AIField<uint32_t>(obj, 0x14) & 0x2000000) && cell == reference) {
            int32_t dist = FUN_005080A0_Dist(x2 - x, y2 - y);
            if (dist < bestDist) {
                bestDist = dist;
                bestId = id;
            }
        }
        id = AIField<uint16_t>(obj, 0x2A);
    } while (id != 0);
    return bestId;
}

/* part of 0x506A00 (at 0x506B5A to 0x506B93): the found candidate's record is told (slot 8, arguments 4, the candidate, 0)
   unless the record already holds this candidate with the flag 0x40, no bit 0x4000000, and the time is less than its
   lastTime + 1000 (then nothing is sent). */
static void S4R_CAIAgentGlobalSuicideMission_NotifyTarget(SAIGlobalSuicideTarget *target, uint32_t now, uint32_t found)
{
    bool skip = (target->flags & 0xFF0) == 0x40 && target->id == found && !(target->flags & 0x4000000) &&
                now < target->lastTime + 0x3E8;
    if (!skip)
        AI_CALL_SLOT8(target, 4, found, 0);
}

namespace game::ai::agents {
/* 0x506A00 (ret 8): slot 1, the tick (thiscall; the two stack arguments: the time now and one more; now is read). When the
   owner's count (+0x248) is not positive, the result is the packed value ((+0x08 of the agent) * 5 << 13) | 1. Otherwise
   the owner's target record (+0x23C) gives a position (0x514A30); the search for a target is:
   - if the record's flags have 0x40 in 0xFF0 and 0x5149F0(1) is true, the record's id is the candidate; when it is still
     checked (0x508360) and within 10 of the position (0x5080A0 of the packed position of the id), the search is skipped;
   - otherwise the search 0x51DA40 (the mask is the player's dword in 0x807724) may replace the candidate when its
     distance is less than the limit minus 10 (the limit is 0x4000, or the distance of the candidate found above);
   - when the candidate is still not 0 (signed), the record's vtable slot 8 is called (4, id, 0) unless the record matches
     the candidate with the flag 0x40, has no bit 0x4000000 and the time is less than its lastTime + 1000 (then no call);
   - with no candidate, the position's packed value is given to the vtable slot 8 (1, packed, 0) instead.
   The flag byte of the original (set to 0, then read when the candidate came from the first test) is 0 in every run, so the
   result is 0 on that path and (value | 0x200) otherwise. */
uint32_t CAIAgentGlobalSuicideMission::Tick(uint32_t now, uint32_t arg2)
{
    (void)arg2;
    uint8_t *owner = static_cast<uint8_t *>(this->owner);
    uint32_t agentValue = this->reserved08[0];   /* +0x08 of the agent, read by the tick */
    uint32_t packedValue = (agentValue * 5) << 13;
    if (static_cast<int32_t>(AIField<uint32_t>(owner, AI_OWNER_TARGET_COUNT)) <= 0)
        return packedValue | 1;

    SAIGlobalSuicideTarget *target = reinterpret_cast<SAIGlobalSuicideTarget *>(owner + AI_OWNER_TARGET);
    int32_t x = 0;
    int32_t y = 0;
    FUN_00514A30_Position(target, &x, &y);
    const game::map::CellIndex cell = game::map::GridIndex(x, y);
    game::ai::MapCellRecordLow(cell);

    uint32_t found = 0;
    int32_t limit = 0x4000;
    bool skipSearch = false;
    if ((target->flags & 0xFF0) == 0x40 && FUN_005149F0_Flag(target, 1)) {
        found = target->id;
        if (FUN_00508360_Check(found, 0xC)) {
            uint32_t packed = FUN_00508AB0_Pos(found);
            int32_t dist = FUN_005080A0_Dist(static_cast<int32_t>(packed & 0xFFFF) - x,
                                             (static_cast<int32_t>(packed) >> 16) - y);
            limit = dist;
            if (dist <= 10)
                skipSearch = true;
        }
    }
    if (!skipSearch) {
        int32_t out[3] = {0, 0, 0};
        uint32_t mask = AI_SEARCH_MASK_TABLE[AIField<uint32_t>(owner, AI_OWNER_PLAYER_INDEX)];
        if (FUN_0051DA40_Search(out, x, y, 0x20, mask) && out[1] < limit - 10)
            found = static_cast<uint32_t>(out[0]);
    }

    if (static_cast<int32_t>(found) > 0) {
        /* the first candidate: the flag byte of the original stays 0 on this path, so the result is 0 */
        S4R_CAIAgentGlobalSuicideMission_NotifyTarget(target, now, found);
        return 0;
    }

    /* no candidate yet: the three kinds 0x2E, 0x2F and 0x30 are searched in turn (FindTarget) */
    found = S4R_CAIAgentGlobalSuicideMission_FindTarget(1, 0x2E, x, y);
    if (found == 0)
        found = S4R_CAIAgentGlobalSuicideMission_FindTarget(1, 0x2F, x, y);
    if (found == 0)
        found = S4R_CAIAgentGlobalSuicideMission_FindTarget(1, 0x30, x, y);
    if (static_cast<int32_t>(found) > 0) {
        S4R_CAIAgentGlobalSuicideMission_NotifyTarget(target, now, found);
    } else {
        /* no target at all: the record gets the cell's packed position (slot 8, arguments 1, packed, 0) */
        uint32_t packed = (static_cast<uint32_t>(y) << 16) + static_cast<uint32_t>(x);
        AI_CALL_SLOT8(target, 1, packed, 0);
    }
    return packedValue | 0x200;
}
} /* namespace game::ai::agents */

/* hook entry points: thin thunks to the members */
void CC_THISCALL S4R_CAIAgentGlobalSuicideMission_DtorBody(CAIAgentGlobalSuicideMission *self) { self->DtorBody(); }
CAIAgentGlobalSuicideMission *CC_THISCALL S4R_CAIAgentGlobalSuicideMission_DeletingDtor(CAIAgentGlobalSuicideMission *self, uint32_t flags) { return self->DeletingDtor(flags); }
void CC_STDCALL S4R_CAIAgentGlobalSuicideMission_Load(CAIAgentGlobalSuicideMission *self, void *stream) { self->Load(stream); }
void CC_STDCALL S4R_CAIAgentGlobalSuicideMission_Save(CAIAgentGlobalSuicideMission *self, void *stream) { self->Save(stream); }
uint32_t CC_THISCALL S4R_CAIAgentGlobalSuicideMission_Tick(CAIAgentGlobalSuicideMission *self, uint32_t now, uint32_t arg2) { return self->Tick(now, arg2); }

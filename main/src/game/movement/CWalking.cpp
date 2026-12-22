/**
 * @file CWalking.cpp
 * @brief CWalking (RTTI, vtable 0x5F933C)
 * @details
 *   the walking objects: the factory 0x5257F0 (`CWalking::Create`), the cell registry 0x525DA0 (Register) and 0x525ED0 (Unregister) with 0x526040 (UnregisterIfListed; the original's ReleaseMapCell: when the object word +0x1C is not 0xFFFF, it calls Unregister with the object and its dword +0x18) and 0x526010 (Reregister); the cell lists at 0x9A4690 (head and count per cell and group), the id to position table 0x9B8CAC. The shared movement of settlers, workers, animals and ships; the callers are the role classes (original), the animals (CAnimal, the object table) and ObjectBase_Slots: the receiver is a game object (the object table), so the name CWalking for it is a guess. Checked: Romans 1 seed trace identical with and without the hooks (7 of 7 lines); about 160 creations, 195 registrations and 130 influence changes in a short run of the mission (temporary counters, removed). Base methods of CWalkingBase (milestone M2a): the job list 0x523840 (`Detach`, fields +0xB4/+0xB8/+0xBC, saves the position in +0x10), the attach 0x5238E0 (`AttachTo`, virtual calls to slots 12 and 15; writes 8 to the target's +0x08, see BUGS.md 81), the base destructor 0x5237A0 (`DestroyBase`, without the original's SEH frame: nothing in it throws) and the deleting destructor 0x523820. Milestone 1 (base methods, shared by all five vtables, hooked): SetFlagsAndAttach 0x523AA0 (goal to none through slot 2, then AttachTo), SetCurrent 0x523AD0 (position; slot 2 when the walker is in no job list; in a job list, a state 1 to 5 walker gets goal -1 through slot 2 with flag 0x40000, 0x523AF1), CellFlagClear 0x523940, CellClosed 0x523960 (blocked, or cost word 0), RecordValue 0x5239A0, RecordIndex 0x5239D0 (slot 16), Goal 0x524BC0 (slot 11). The cell tables 0x681CF0 (blocked bytes) and 0x681E08 (cost words) and the record index 0x9A4124 are pointers that the original loads first; the records are game::map::TileRecord (RecordValue reads the sector). The field +0x10 is named `goal` (it was `savedPos`). Milestone 2 (destructors, hooked): the deleting destructors of the four subclasses, 0x524DD0 (Normal), 0x524E50 (Worker), 0x524F50 (Catapult) and 0x525410 (Ship): the same code as CWalkingBase's 0x523820 (DestroyBase through the thunks 0x524DF0, 0x524E70, 0x524F70 and 0x525430, which are no longer called), and the abstract CWalking's 0x523800 (sets its vtable 0x5F933C and frees; no detach, no instance of that type). Still original, boundary and reasons: slot 0 0x525A00 (the walker's debug dump; the same stream-library pattern as 0x44EEF0, kept by the existing decision); Milestone 4 (hooked): GoalCheck 0x523C90 (`CWalkingBase::GoalCheck`: the state from the goal and the record values of the cells; the trace text of its no-record branch is the original's; checked: 397 calls in romans1, the trace identical with it skipped (7 of 7), and a mutation that returns at once changed 6 of 7 lines; the branch "goal reached" alone was not reached), and SpreadJob 0x523B20 (the name is a guess: the walkers of the job list go to the cells of the spiral table; BUGS.md 132; not reached in romans1, so unverified). Milestone 3 (slot 2, hooked): SetPosition 0x523A20 (the goal and its cell, the state 8 at +0x08 with a goal, the flags; the calls through slot 2 in SetFlagsAndAttach and SetCurrent are now direct). The state at +0x08 is one dword: `State()` and `SetState()` read and write its bytes id (low word), flag and pad0B; the registry reads the low word as its index (see BUGS 81). Checked: 2053 hooks, 0 mismatches; romans1 seed trace identical with the hook skipped (7 of 7); SetPosition ran 2190 times in romans1 (temporary log, removed); a mutation (a goal sets state 0) changed all 7 lines. Still original: slot 3 0x523EA0 (the state machine: states 0 to 9 by a jump table at 0x5246D8; its helpers 0x523C90 and 0x523B20 are rebuilt, see Milestone 4); slot 4 0x524700 (the scan of the neighbour cells, with the other overrides); slot 8 0x524CC0 and slot 13 0x524BD0 (switches on the state); slot 9 0x524D00 (uses slot 7 of the position and 0x518730); slot 17 0x523A00 (the search wrapper: it forwards to the CAStar64 search 0x5194B0 on the object 0x81FE00, see CAStar64.cpp; the Worker wrapper 0x524EE0 has the same shape with ecx 0x81FDF0; both are still original. The Catapult slot 0x525090 and the Ship slot 0x525490 are their own functions, not wrappers: 0x525090 holds the catapult's neighbour loop, the caller of BUGS row 131; 0x525490 calls 0x526D90 and is not read yet). The subclass overrides of the slots 4 to 7 and 14 to 17 (e.g. 0x524E80, 0x524F80, 0x525440) and the kind getters 0x524DC0, 0x524E40, 0x524F40, 0x525400 (slot 15: 0, 1, 3, 4; AttachTo takes the kind from them) are original. Checked: romans1 seed trace identical with the seven base hooks skipped (6 of 6 lines) and with the destructor hooks skipped (7 of 7); a mutation (CellClosed always 0) changed all 6 compared lines. Romans 1 (menu, 4 s in game): 1144 of 1144 installed, no exception; random map: runs through. The viking ship test (`viking-ship-move.ps1`) with the base hooks on and off: 7 of 7 trace lines identical, no exception; CellFlagClear, CellClosed, RecordValue and RecordIndex ran in romans1 and the ship test; SetFlagsAndAttach, SetCurrent and Goal did not run in any test (their hooks are unverified), and neither did the destructors in romans1 (5 s); the screenshot does not confirm that the ship moved to the clicked point (not verified).
 */

/*
 * CWalking.cpp - CWalking (CWalking.hpp): the factory 0x5257F0, the cell registry 0x525DA0 / 0x525ED0 with
 * 0x526040 and 0x526010, and the common constructor part (the subclasses' constructors are in their own files).
 *
 * The tables: the object table CObjectList (ids to walkers), the id -> position table 0x9B8CAC (ints, -1 = not
 * registered), the cell lists 0x9A4690 (per cell and group: a head id and a count, 5 groups per cell, 64 cells
 * per row), and the groups' influence through CWalkingCells (0x51BE00).
 */
#include "game/map/TileRecord.hpp"
#include "StoreVtable.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/movement/CWalking.hpp"
#include "game/simulation/ObjectProperties.hpp"
#include "game/map/MapPosition.hpp"
#include "game/movement/CWalkingCells.hpp"
#include "game/movement/CWalkingNormal.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/movement/CWalkingWorker.hpp"
#include "game/movement/CWalkingCatapult.hpp"
#include "game/movement/WalkKinds.hpp"
#include "game/map/HexDistance.hpp"
#include "game/astar/AStarTiling.hpp"
#include "game/movement/WalkRegistry.hpp"
#include "game/simulation/CObjectList.hpp"

using game::simulation::CObjectList;

namespace game {
namespace movement {

#define WALK_ID_POS    ((game::map::MapPosition *)0x009B8CAC)  /* by id: the position; the dword -1 (x and y 0xFFFF) when not registered */
#define WALK_TABLE_A   ((int *)0x009A4174)  /* by word at +0x0C, for flags with bit 2 or 6 */
#define WALK_TABLE_B   ((int *)0x009B8B90)  /* by word at +0x0C, for flags with bit 0 */
/* the record number of each cell (a pointer at 0x681DFC, a word per cell), used by SpreadJob and GoalCheck.
   The other tables ((game::map::Landscape::Get().CellFlags()), (game::map::Landscape::Get().TerritoryIndex()), WALK_ROW_WIDTH) are in WalkTables.hpp. */
/* the spiral of SpreadJob: entry k (1 to 0xFA0) is the step (dx, dy) as two signed bytes at 4k and 4k+1 */
#define WALK_SPIRAL       ((int8_t *)0x0066E6EC)
#define WALK_SPIRAL_LAST  0xFA0
/* the six cell offsets of the cells around a walker (filled at run time) and the six packed steps of a goal */
#define WALK_NEAR_CELLS   ((int *)0x00681E20)
#define WALK_GOAL_STEPS   ((int *)0x005F7FC8)
/* the trace of GoalCheck for a cell without a record value (the original's text at 0x6608A0) */
#define WALK_GOALCHECK_TRACE "### CWalkingBase::GoalCheck(): Current sector id is 0! (%i, %i), is blocked land %i, owner %i, sector %i, eco-sector %i, entity %i, not blocked %i. ###"

/* the sector of the record of a cell */
static int CellRecordValue(int cell)
{
    return ::game::map::TileRecord::At((game::map::Landscape::Get().TileIds())[cell]).Sector();
}

/* the next entry of the spiral: 1 after the last one (0xFA0) */
static int NextSpiral(int k)
{
    return k + 1 > WALK_SPIRAL_LAST ? 1 : k + 1;
}

/* the value of a walker's virtual slot 7 (RecordValue in the base; an override in Worker and Catapult) */
static int VirtRecordValue(CWalking *w, int index)
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 7))(w, index);
}

/* the value of a walker's virtual slot 5 (CellFlagClear in the base; overridden in Worker, Catapult and Ship) */
static int VirtCellFlagClear(CWalking *w, int cell)
{
    return ((int (CC_THISCALL *)(void *, int))VFUNC(w, 5))(w, cell);
}

/* the cell list entry: a head id and a count (the count is a short) */
struct WalkCellList {
    uint16_t head;
    int16_t  count;
};
#define WALK_CELL_LISTS ((WalkCellList *)0x009A4690)

/* the group of a registered walker's list entry (the three flag tests of 0x525DA0) */
static int ListGroup(uint8_t flag)
{
    return ((((flag & 0x50) != 0) << 1 | ((flag & 0x88) != 0)) << 1) | ((flag & 0x86) != 0);
}

/* the cell number of (x, y): rows of 0x40 numbers (the original's stride; a row is not checked against the map width) */
static int CellNumber(int x, int y)
{
    return y * 0x40 + x;
}

/* the index of a walker's entry in WALK_CELL_LISTS: 5 entries per cell, one for each ListGroup. The cell is the
   position's cell x and y (game/map::MapPosition.hpp); the sub-cell bits are not used by the registry */
static int ListIndex(game::map::MapPosition pos, uint8_t flag)
{
    return ListGroup(flag) + CellNumber(pos.BlockX(), pos.BlockY()) * 5;
}

/* the influence of a walker: 0 when it adds none, else the value for CWalkingCells::Add. The walker's own
   influence is its group's (+0x0C table) and the table of its kind (flag bit 0) or 1 for the bit-6 kind */
static bool InfluenceValue(const simulation::ObjectProperties &w, int *value)
{
    if ((w.flag & 1) == 0) {
        if ((w.flag & 6) != 0) {
            *value = WALK_TABLE_A[w.type];
        } else if ((w.flag & 0x40) == 0) {
            return false;
        } else {
            *value = 1;
        }
    } else {
        *value = WALK_TABLE_B[w.type];
    }
    return *value != 0;
}

/* 0x5257F0 (cdecl, two arguments) */
CWalking *CWalking::Create(int kind, int arg)
{
    WalkConstructor construct = WalkKinds::Constructor(kind);   /* the kinds of the table (a kind not registered: NULL) */
    if (construct == 0)
        return 0;
    void *mem = game_new(0xC0);
    if (mem != 0)
        return construct((CWalking *)mem, arg);
    return 0;
}
CWalking *CWalking::Init(CWalking *self, void *vtbl, int kind, int arg)
{
    uint32_t *w = (uint32_t *)self;
    for (int i = 1; i < 0x30; i++) /* the dwords after the vtable: 0x2F of them */
        w[i] = 0;
    w[1]  = (uint32_t)kind;
    w[2]  = 1;
    w[13] = (uint32_t)arg; /* +0x34 */
    self->vtbl = vtbl;
    return self;
}

/* 0x525DA0 (cdecl): register at position pos; a walker already listed is unregistered first */
void WalkRegistry::Register(simulation::ObjectProperties &w, game::map::MapPosition pos)
{
    if ((w.flag & 0xDF) == 0)
        return;
    if (static_cast<int>(WALK_ID_POS[w.id]) >= 0)
        UnregisterIfListed(w); /* 0x526040 */
    WALK_ID_POS[w.id] = pos;

    if (Any(w.flags & simulation::ObjectFlags::ClassMask)) {
        int value;
        if (InfluenceValue(w, &value))
            CWalkingCells::Add(pos.BlockX(), pos.BlockY(), w.byte20 >> 4, value);
    }

    int idx = ListIndex(pos, w.flag);
    uint16_t old = WALK_CELL_LISTS[idx].head;
    /* the new head: previous 0, next the old head */
    w.prevId = 0;
    w.nextId = old;
    WALK_CELL_LISTS[idx].head = w.id;
    if (old != 0)
        CObjectList::Instance()[old]->hdr.prevId = w.id;
    WALK_CELL_LISTS[idx].count = (int16_t)(WALK_CELL_LISTS[idx].count + 1);
}

/* 0x525ED0 (cdecl): unregister from the position it was registered at */
void WalkRegistry::Unregister(simulation::ObjectProperties &w, game::map::MapPosition pos)
{
    if ((w.flag & 0xDF) == 0)
        return;
    const game::map::MapPosition stored = WALK_ID_POS[w.id];
    if (static_cast<int>(stored) < 0)
        return;
    pos = stored;
    WALK_ID_POS[w.id] = game::map::MapPosition::None();
    if (Any(w.flags & simulation::ObjectFlags::ClassMask)) {
        int value;
        if (InfluenceValue(w, &value))
            CWalkingCells::Add(pos.BlockX(), pos.BlockY(), w.byte20 >> 4, -value);
    }

    int idx = ListIndex(pos, w.flag);
    WALK_CELL_LISTS[idx].count = (int16_t)(WALK_CELL_LISTS[idx].count - 1);
    if (w.prevId == 0)
        WALK_CELL_LISTS[idx].head = w.nextId;
    else
        CObjectList::Instance()[w.prevId]->hdr.nextId = w.nextId;
    if (w.nextId != 0)
        CObjectList::Instance()[w.nextId]->hdr.prevId = w.prevId;
    w.prevId = 0xFFFF; /* not listed */
    w.nextId = 0;
}

/* 0x526040 (cdecl): listed when the link is not 0xFFFF */
void WalkRegistry::UnregisterIfListed(simulation::ObjectProperties &w)
{
    if (((uint32_t)w.prevId | ((uint32_t)w.nextId << 16)) != 0xFFFF)
        Unregister(w, w.pos);
}

/* 0x526010 (cdecl): unregister if listed, then register at its own position (+0x18) */
void WalkRegistry::Reregister(simulation::ObjectProperties &w)
{
    if (((uint32_t)w.prevId | ((uint32_t)w.nextId << 16)) != 0xFFFF)
        Unregister(w, w.pos);
    Register(w, w.pos);
}

/* 0x526060 (cdecl, the walker and pos): the registry follows a walker that moved. A walker that is listed and
   whose stored cell (or pos, when none is stored: then it is registered there) lies in another block (x >> 4, y >> 4)
   is unregistered from that cell and registered at its own position; otherwise the id's stored position becomes its
   own position. The name is a guess. */
void WalkRegistry::UpdateRegistration(simulation::ObjectProperties &w, game::map::MapPosition pos)
{
    if ((w.flag & 0xDF) == 0 || w.prevId == 0xFFFF)
        return;
    const int stored = static_cast<int>(WALK_ID_POS[w.id]);
    int cur = static_cast<int>(pos);
    if (stored < 0)
        Register(w, pos);
    else
        cur = stored;
    const int own = static_cast<int>(w.pos);
    if ((((cur >> 4) & 0xFFF) == ((own >> 4) & 0xFFF)) && ((cur >> 20) == (own >> 20))) {
        WALK_ID_POS[w.id] = w.pos;
        return;
    }
    Unregister(w, game::map::MapPosition(cur));
    Reregister(w);
}

void CWalking::Register(game::map::MapPosition pos) { WalkRegistry::Register(hdr, pos); }
void CWalking::Unregister(game::map::MapPosition pos) { WalkRegistry::Unregister(hdr, pos); }
void CWalking::UnregisterIfListed() { WalkRegistry::UnregisterIfListed(hdr); }
void CWalking::Reregister() { WalkRegistry::Reregister(hdr); }
void CWalking::UpdateRegistration(game::map::MapPosition pos) { WalkRegistry::UpdateRegistration(hdr, pos); }

/* the vtables: the base class (set while the base destructor detaches) and CWalking itself */
#define WALK_VTBL_BASE ((void *)0x005F937C)
#define WALK_VTBL      ((void *)0x005F933C)

/* 0x523840 (fastcall): the walker leaves its job list. The list's head is the first member; a member after the
   head takes the head's place. Returns the new head (0 when the list is empty). The original also keeps the
   position in +0x10 (goal). */
CWalking *CWalking::Detach()
{
    goal = pos;
    CWalking *prev = linkPrev;
    if (prev != 0) {
        if (linkNext == 0) {
            prev->linkNext = 0;
        } else {
            prev->linkNext = linkNext;
            linkNext->linkPrev = prev;
        }
        linkPrev = 0;
        linkNext = 0;
        linkHead = 0;
        return 0;
    }
    CWalking *next = linkNext;
    linkPrev = 0;
    linkNext = 0;
    linkHead = 0;
    if (next != 0) {
        /* next becomes the head: the others of the list point to it */
        CWalking *after = next->linkNext;
        next->linkPrev = 0;
        next->linkHead = 0;
        for (; after != 0; after = after->linkNext)
            after->linkHead = next;
    }
    return next;
}

/* 0x5238E0 (thiscall, one argument): the walker joins the job list of target, right after it. Its kind is then
   the value of target's virtual slot 15. The original writes 8 into target's dword at +0x08 when target's +0x10
   is not negative (kept as it is; the reason is not known). */
void CWalking::AttachTo(CWalking *target)
{
    if (linkHead == target)
        return;
    Detach(); /* virtual slot 12 (0x523840): the same function in all five walker vtables, so a direct call */
    linkPrev = target;
    linkNext = target->linkNext;
    linkHead = target;
    if (target->linkNext != 0)
        target->linkNext->linkPrev = this;
    target->linkNext = this;
    if (static_cast<int>(target->goal) >= 0)
        target->SetState(8); /* bug of the original kept: writes the id and flag of target (the state dword) */
    kind = ((int (CC_THISCALL *)(void *))VFUNC(target, 15))(target);
}

/* 0x5237A0 (fastcall): the base destructor. The vtable is CWalkingBase while the walker detaches (the original
   runs this with an SEH frame, which only restores the exception list; nothing in here throws). */
void CWalking::DestroyBase()
{
    vtbl = WALK_VTBL_BASE;
    Detach();
    vtbl = WALK_VTBL;
}

/* 0x523820 (thiscall, one argument): the deleting destructor of CWalkingBase; the subclasses' ones (0x524DD0 and
   the others) run the same code */
void *CWalking::DeletingDestructor(int flags)
{
    DestroyBase();
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x523800 (thiscall, one argument): the abstract CWalking's deleting destructor (vtable 0x5F933C); no detach */
void *CWalking::AbstractDeletingDestructor(int flags)
{
    vtbl = WALK_VTBL;
    if ((flags & 1) != 0)
        game_delete(this);
    return this;
}

/* 0x5237F0 (thiscall, no arguments; ret 0): stores the abstract CWalking vtable only */
void CWalking::SetVtableOnly()
{
    StoreVtable(this, WALK_VTBL);
}

/* 0x414250 (thiscall, one argument: pos; ret 4): the current position (+0x18) becomes the argument */
void CWalking::SetPos(game::map::MapPosition value)
{
    pos = value;
}

/* 0x4142B0 (thiscall, one argument: the count; ret 4): stepCount (+0x24) becomes the argument */
void CWalking::SetStepCount(int value)
{
    stepCount = value;
}

/* 0x414320 (thiscall, one argument: pos; ret 4): nextPos (+0x2C), the position Walk moves to next, becomes the argument */
void CWalking::SetNextPos(game::map::MapPosition value)
{
    nextPos = value;
}

/* 0x414310 (thiscall, one argument: the flags; ret 4): stateFlags (+0x30) becomes the argument */
void CWalking::SetStateFlags(int value)
{
    stateFlags = value;
}

/* 0x523AA0 (thiscall, two arguments: target, flags): the goal becomes none through the virtual slot 2 (the same
   function in all five tables; it is rebuilt in the next step), then the walker joins target's job list */
void CWalking::SetFlagsAndAttach(CWalking *target, int flags)
{
    SetPosition(-1, flags); /* slot 2 of every walker vtable (0x523A20) */
    AttachTo(target);
}

/* 0x523A20 (thiscall, two arguments: pos, flags; slot 2 of all five vtables). pos >= 0 is a goal: the goal and the
   cell index (y * width + x, the row width at 0x6829A8; x in the low word, y in the high word) are stored, and the
   state becomes 8. pos -1 clears the goal and the cell, and the state is 0 for -1 and 1 for any other negative pos.
   Then the walker's flags are the argument's flags masked with 0xFFF43060 or'ed with the walker's own (+0x34) and
   stored; the goal is copied to +0x14; +0x24 and +0x44 are cleared; the current position (+0x18) becomes the goal
   unless flag 0x40000 is set. */
void CWalking::SetPosition(game::map::MapPosition goalPos, int flags)
{
    int masked = flags & 0xFFF43060;
    const int raw = static_cast<int>(goalPos);
    if (raw >= 0) {
        goal = goalPos;
        cell20 = game::map::Landscape::Get().Index(goalPos);
        SetState(8);
    } else {
        goal = game::map::MapPosition::None();
        cell20 = 0;
        SetState(raw != -1 ? 1 : 0);
    }
    stateFlags = arg | masked;
    word44 = 0;
    goal14 = goal;
    stepCount = 0;
    if ((masked & 0x40000) == 0)
        pos = goal;
}

/* the job state: the dword at +0x08, whose bytes are id (low), flag and pad0B (high) */
int CWalking::State() const
{
    return (int)((uint32_t)id | ((uint32_t)flag << 16) | ((uint32_t)pad0B << 24));
}

void CWalking::SetState(int value)
{
    id = (uint16_t)value;
    flag = (uint8_t)((uint32_t)value >> 16);
    pad0B = (uint8_t)((uint32_t)value >> 24);
}

/* 0x523B20 (thiscall, two arguments: center, flags; ret 8). The name is a guess. The walkers after this one in its
   job list each go to a cell of the spiral (0x66E6EC, from entry 1): the first cell whose record value is the centre
   cell's, that is not blocked and lies in the grid (both coordinates below the row width, compared as unsigned).
   Each walker gets SetPosition (slot 2, the same function in all five vtables, so a direct call) with the cell's
   position and this walker's flags (+0x30 or'ed with the argument, masked). The search has no bound: the counter at
   [esp+0x14] is written and never tested, so a list with no such cell does not end (BUGS.md 132). */
void CWalking::SpreadJob(int center, int flags)
{
    const game::map::MapPosition centerAt(center);
    int x0 = centerAt.X();
    int y0 = centerAt.Y();
    int width = game::map::Landscape::Get().Size();
    int value0 = CellRecordValue(y0 * width + x0);
    if (value0 == 0)
        return;
    CWalking *w = linkNext;
    if (w == 0)
        return;
    int k = 1;
    while (w != 0) {
        int x, y;
        for (;;) {
            x = x0 + 2 * WALK_SPIRAL[k * 4];
            y = y0 + 2 * WALK_SPIRAL[k * 4 + 1];
            if ((uint32_t)y < (uint32_t)width && (uint32_t)x < (uint32_t)width) {
                int cell = y * width + x;
                if (CellRecordValue(cell) == value0 && ((game::map::Landscape::Get().CellFlags())[cell] & 1) == 0)
                    break;
            }
            k = NextSpiral(k);
        }
        w->SetPosition(game::map::MapPosition::Pack(x, y), (stateFlags | flags) & 0xFFF43060);
        k = NextSpiral(k);
        w = w->linkNext;
    }
}

/* 0x523C90 (thiscall, one argument: pos; ret 4). The name is the original's own: the trace text says
   CWalkingBase::GoalCheck(). It decides the state from the goal (+0x10), the cell of the goal (+0x20) and the
   copy of the goal (+0x14), by the record values of the cells (slot 7). Flag 0x1000 of +0x30 selects the distance
   test (HexDistance of the goal's offset, 0x51BCA0). A cell with no record value (0) is traced and sets state 1. */
void CWalking::GoalCheck(game::map::MapPosition pos)
{
    int x = pos.X();
    int y = pos.Y();
    int width = game::map::Landscape::Get().Size();
    int cell = y * width + x;
    int v = VirtRecordValue(this, cell);
    if (v == 0) {
        int blocked = (game::map::Landscape::Get().CellFlags())[cell] & 1;
        const game::map::TileRecord &record = ::game::map::TileRecord::At((game::map::Landscape::Get().TileIds())[cell]);
        int cost = blocked ? 0 : (int)::game::map::Landscape::Get().CellWords()[cell];
        int flag = VirtCellFlagClear(this, cell) & 0xFF;
        S4R_Trace(WALK_GOALCHECK_TRACE, x, y, blocked, (int)record.OwningPlayer(), (int)record.Sector(), (int)record.EcoSector(), cost, flag);
        SetState(1);
        return;
    }
    if ((stateFlags & 0x1000) == 0) {
        if (static_cast<int>(pos) == static_cast<int>(goal)) {
            SetState(3);
            return;
        }
        if ((stateFlags & 0x40) != 0)
            return;
        if (v == VirtRecordValue(this, cell20))
            return;
        SetState(1);
        return;
    }
    int dx = goal.X() - x;
    int dy = goal.Y() - y;
    if (game::map::HexDistance(dx, dy) <= 1) {
        SetState(3);
        return;
    }
    if (v == VirtRecordValue(this, cell20)) {
        goal14 = goal;
        return;
    }
    const game::map::MapPosition g14 = goal14;
    int cell14 = g14.Y() * width + g14.X();
    if (v == VirtRecordValue(this, cell14))
        return;
    for (int k = 0; k < 6; k++) {
        int nearCell = cell20 + WALK_NEAR_CELLS[k];
        if (v == VirtRecordValue(this, nearCell)) {
            goal14 = goal.Plus(static_cast<uint32_t>(WALK_GOAL_STEPS[k]));
            return; /* the original's test "k < 6" after this store is always true here */
        }
    }
    SetState(1);
}

/* 0x523AD0 (thiscall, two arguments: pos, flags): the current position is pos. A walker in no job list (+0xBC
   is 0) sets its goal through the virtual slot 2 (pos, flags). A walker in a job list (0x523AF1): when its dword at
   +0x08 is 1 to 5, its goal is cleared through slot 2 with flags | 0x40000; otherwise nothing more. The dword at
   +0x08 is read as one dword, as the original does (the id word and the flag byte together). */
void CWalking::SetCurrent(game::map::MapPosition pos, int flags)
{
    this->pos = pos;
    if (linkHead == 0) {
        SetPosition(pos, flags); /* slot 2 */
        return;
    }
    int dword08 = State(); /* +0x08: the job state (see the comment above) */
    if (dword08 >= 1 && dword08 <= 5)
        SetPosition(game::map::MapPosition::None(), flags | 0x40000); /* slot 2 */
}

/* 0x523940 (thiscall, one argument): 1 when the cell's blocked bit (bit 0 of the byte at 0x681CF0) is clear */
int CWalking::CellFlagClear(int cell)
{
    return (~(game::map::Landscape::Get().CellFlags())[cell]) & 1;
}

/* 0x523960 (thiscall, one argument): 1 when the cell is blocked (bit 0 of 0x681CF0) or its word at 0x681E08 is 0 */
int CWalking::CellClosed(int cell)
{
    if (((game::map::Landscape::Get().CellFlags())[cell] & 1) != 0)
        return 1;
    return ::game::map::Landscape::Get().CellWords()[cell] == 0;
}

/* 0x5239A0 (thiscall, one argument): the sector of the TileRecord of the walker index (the record number
   is the word at 0x9A4124[index]; game/map/TileRecord.hpp) */
int CWalking::RecordValue(int index)
{
    uint16_t rec = (game::map::Landscape::Get().TerritoryIndex())[index];
    return game::map::TileRecord::At(rec).Sector();
}

/* 0x5239D0 (thiscall, one argument): the record number of a walker index (the word at 0x9A4124) */
int CWalking::RecordIndex(int index)
{
    return (game::map::Landscape::Get().TerritoryIndex())[index];
}

/* 0x5239F0 (thiscall, no argument): the low nibble of the walker's arg (+0x34) */
int CWalking::ArgLowNibble() const
{
    return arg & 0xF;
}

/* 0x524CC0 (thiscall, no argument; slot 8): the state dword is compared unsigned with 9 (above: -1); states 6 and 9
   give the next position (+0x2C), the other states -1 */
game::map::MapPosition CWalking::PendingNextPos() const
{
    uint32_t st = (uint32_t)State();
    if (st > 9)
        return game::map::MapPosition::None();
    if (st == 6 || st == 9)
        return nextPos;
    return game::map::MapPosition::None();
}

/* 0x524D00 (thiscall, three arguments, ret 0xC; slot 9): the cell of a packed position (y * row width + x) is read through
   the virtual slot 7 (the record value); when the two values differ and the one of from is not 0, FindPath runs with a
   0x48-byte result buffer (the stack buffer of the original, at esp+0x10) and its first dword is the step when FindPath
   returns nonzero */
game::map::MapPosition CWalking::NextStep(int from, int to)
{
    const game::map::MapPosition fromAt(from);
    const game::map::MapPosition toAt(to);
    int cellFrom = game::map::Landscape::Get().Index(fromAt);
    int cellTo = game::map::Landscape::Get().Index(toAt);
    int valueFrom = VirtRecordValue(this, cellFrom);
    int valueTo = VirtRecordValue(this, cellTo);
    if (valueTo != valueFrom && valueFrom != 0) {
        uint8_t result[0x48];
        int flags = stateFlags | 0x40;
        int found = game::astar::AStarTiling::FindPath(game::map::MapPosition(from), game::map::MapPosition(to), result, (unsigned)flags);
        if (found != 0)
            return game::map::MapPosition(*(int *)result);
    }
    return game::map::MapPosition(to);
}

/* the distance of a position from the goal, as the value of Priority's state 6 (the x and y of both are the low word
   and the high word; the x difference is taken from the low words) */
static int PriorityDistance(game::map::MapPosition at, game::map::MapPosition goalAt)
{
    int dx = at.X() - goalAt.X();
    int dy = at.Y() - goalAt.Y();
    int d = game::map::HexDistance(dx, dy);
    return d > 14 ? 15 : d + 1;
}

/* 0x524BD0 (thiscall, one argument; slot 13; ret 4): see the header. The argument is not read by the original. */
int CWalking::Priority() const
{
    uint32_t st = (uint32_t)State();
    if (st <= 5)
        return (int)st + 1;
    switch (st) {
    case 6:
        /* the goal is the next position: the distance of the waypoint (+0x28) from the goal, shifted by 4; else the
           distance of the next position from the goal, shifted by 8 */
        if (static_cast<int>(goal14) == static_cast<int>(nextPos))
            return PriorityDistance(waypoint, goal) << 4;
        return PriorityDistance(nextPos, goal) << 8;
    case 7:
        return 0x1000;
    case 8:
        return 0x2000;
    case 9:
        return 0x4000;
    default:
        return 0;
    }
}

/* 0x524BC0 (thiscall, no argument): the goal position (+0x10) */
game::map::MapPosition CWalking::Goal()
{
    return goal;
}

}
}

/* the hooks of the base methods (CWalking.hpp) */
game::movement::CWalking *CC_FASTCALL S4R_CWalkingBase_Detach(game::movement::CWalking *self) { return self->Detach(); }
void CC_THISCALL S4R_CWalkingBase_AttachTo(game::movement::CWalking *self, game::movement::CWalking *target) { self->AttachTo(target); }
void CC_FASTCALL S4R_CWalkingBase_DestroyBase(game::movement::CWalking *self) { self->DestroyBase(); }
void *CC_THISCALL S4R_CWalkingBase_DeletingDestructor(game::movement::CWalking *self, int flags) { return self->DeletingDestructor(flags); }
void *CC_THISCALL S4R_CWalking_AbstractDeletingDestructor(game::movement::CWalking *self, int flags) { return self->AbstractDeletingDestructor(flags); }
void CC_THISCALL S4R_CWalking_SetVtableOnly(game::movement::CWalking *self) { self->SetVtableOnly(); __asm__ __volatile__("" ::: "memory"); }
void CC_THISCALL S4R_CWalking_SetPos(game::movement::CWalking *self, int value) { self->SetPos(game::map::MapPosition(value)); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CWalking_SetStepCount(game::movement::CWalking *self, int value) { self->SetStepCount(value); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CWalking_SetNextPos(game::movement::CWalking *self, int value) { self->SetNextPos(game::map::MapPosition(value)); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CWalking_SetStateFlags(game::movement::CWalking *self, int value) { self->SetStateFlags(value); S4R_NO_TAIL_JUMP(); }
void CC_THISCALL S4R_CWalkingBase_SetPosition(game::movement::CWalking *self, int pos, int flags) { self->SetPosition(game::map::MapPosition(pos), flags); }
void CC_THISCALL S4R_CWalkingBase_SpreadJob(game::movement::CWalking *self, int center, int flags) { self->SpreadJob(center, flags); }
void CC_THISCALL S4R_CWalkingBase_GoalCheck(game::movement::CWalking *self, int pos) { self->GoalCheck(game::map::MapPosition(pos)); }
void CC_THISCALL S4R_CWalkingBase_SetFlagsAndAttach(game::movement::CWalking *self, game::movement::CWalking *target, int flags) { self->SetFlagsAndAttach(target, flags); }
void CC_THISCALL S4R_CWalkingBase_SetCurrent(game::movement::CWalking *self, int pos, int flags) { self->SetCurrent(game::map::MapPosition(pos), flags); }
int CC_THISCALL S4R_CWalkingBase_CellFlagClear(game::movement::CWalking *self, int cell) { return self->CellFlagClear(cell); }
int CC_THISCALL S4R_CWalkingBase_CellClosed(game::movement::CWalking *self, int cell) { return self->CellClosed(cell); }
int CC_THISCALL S4R_CWalkingBase_RecordValue(game::movement::CWalking *self, int index) { return self->RecordValue(index); }
int CC_THISCALL S4R_CWalkingBase_RecordIndex(game::movement::CWalking *self, int index) { return self->RecordIndex(index); }
int CC_THISCALL S4R_CWalkingBase_ArgLowNibble(game::movement::CWalking *self) { return self->ArgLowNibble(); }
int CC_THISCALL S4R_CWalkingBase_PendingNextPos(game::movement::CWalking *self) { return static_cast<int>(self->PendingNextPos()); }
int CC_THISCALL S4R_CWalkingBase_Priority(game::movement::CWalking *self, int unused) { (void)unused; return self->Priority(); }
int CC_THISCALL S4R_CWalkingBase_NextStep(game::movement::CWalking *self, int from, int to, int unused) { (void)unused; return static_cast<int>(self->NextStep(from, to)); }
int CC_THISCALL S4R_CWalkingBase_Goal(game::movement::CWalking *self) { return static_cast<int>(self->Goal()); }

/* cdecl thunks for the hooks */
game::movement::CWalking *CC_CDECL S4R_CWalking_Create(int kind, int arg) { return game::movement::CWalking::Create(kind, arg); }
void CC_CDECL S4R_CWalking_Register(game::movement::CWalking *self, int pos) { self->Register(game::map::MapPosition(pos)); }
void CC_CDECL S4R_CWalking_Unregister(game::movement::CWalking *self, int pos) { self->Unregister(game::map::MapPosition(pos)); }
void CC_CDECL S4R_CWalking_UnregisterIfListed(game::movement::CWalking *self) { self->UnregisterIfListed(); }
void CC_CDECL S4R_CWalking_Reregister(game::movement::CWalking *self) { self->Reregister(); }
void CC_CDECL S4R_CWalking_UpdateRegistration(game::movement::CWalking *self, int pos) { self->UpdateRegistration(game::map::MapPosition(pos)); }

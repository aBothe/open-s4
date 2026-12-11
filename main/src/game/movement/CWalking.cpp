/*
 * CWalking.cpp - CWalking (CWalking.hpp): the factory 0x5257F0, the cell registry 0x525DA0 / 0x525ED0 with
 * 0x526040 and 0x526010, and the common constructor part (the subclasses' constructors are in their own files).
 *
 * The tables: the object table 0x738A4C (ids to walkers), the id -> position table 0x9B8CAC (ints, -1 = not
 * registered), the cell lists 0x9A4690 (per cell and group: a head id and a count, 5 groups per cell, 64 cells
 * per row), and the groups' influence through CWalkingCells (0x51BE00).
 */
#include "s4.h"
#include "game/movement/CWalking.hpp"
#include "game/movement/CWalkingCells.hpp"
#include "game/movement/CWalkingNormal.hpp"
#include "game/movement/CWalkingWorker.hpp"
#include "game/movement/CWalkingCatapult.hpp"
#include "game/movement/CWalkingShip.hpp"

namespace game {
namespace movement {

#define WALK_OBJECTS   ((CWalking **)0x00738A4C)
#define WALK_ID_POS    ((int *)0x009B8CAC)  /* by id: the position, -1 when not registered */
#define WALK_TABLE_A   ((int *)0x009A4174)  /* by word at +0x0C, for flags with bit 2 or 6 */
#define WALK_TABLE_B   ((int *)0x009B8B90)  /* by word at +0x0C, for flags with bit 0 */
/* the cell tables (named by use; the owners are not known): the original loads a POINTER from each address
   (mov eax, [0x681CF0]), so the tables are reached through it. Bit 0 of the byte is the blocked bit; the word is
   the cost (0 = closed). */
#define WALK_CELL_FLAGS   (*(uint8_t **)0x00681CF0)
#define WALK_CELL_COST    (*(uint16_t **)0x00681E08)
/* by walker index: the record number (a pointer at 0x9A4124, as above); the records (20 bytes each) are a plain
   array at 0x9040F8: +0 a dword (low nibble: kind), +4 a dword whose low word is read by RecordValue */
#define WALK_INDEX_RECORD (*(uint16_t **)0x009A4124)
#define WALK_RECORDS      ((uint8_t *)0x009040F8)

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

/* the influence of a walker: 0 when it adds none, else the value for CWalkingCells::Add. The walker's own
   influence is its group's (+0x0C table) and the table of its kind (flag bit 0) or 1 for the bit-6 kind */
static bool InfluenceValue(const CWalking *w, int *value)
{
    if ((w->flag & 1) == 0) {
        if ((w->flag & 6) != 0) {
            *value = WALK_TABLE_A[w->word0C];
        } else if ((w->flag & 0x40) == 0) {
            return false;
        } else {
            *value = 1;
        }
    } else {
        *value = WALK_TABLE_B[w->word0C];
    }
    return *value != 0;
}

/* 0x5257F0 (cdecl, two arguments) */
CWalking *CWalking::Create(int kind, int arg)
{
    switch (kind) {
    case 0: {
        void *mem = game_new(0xC0);
        if (mem != 0)
            return CWalkingNormal::Construct((CWalking *)mem, arg);
        break;
    }
    case 1: {
        void *mem = game_new(0xC0);
        if (mem != 0)
            return CWalkingWorker::Construct((CWalking *)mem, arg);
        break;
    }
    case 3: {
        void *mem = game_new(0xC0);
        if (mem != 0)
            return CWalkingCatapult::Construct((CWalking *)mem);
        break;
    }
    case 4: {
        void *mem = game_new(0xC0);
        if (mem != 0)
            return CWalkingShip::Construct((CWalking *)mem);
        break;
    }
    }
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

/* 0x525DA0 (cdecl) */
void CWalking::Register(int pos)
{
    if ((flag & 0xDF) == 0)
        return;
    if (WALK_ID_POS[id] >= 0)
        UnregisterIfListed(); /* 0x526040 */
    WALK_ID_POS[id] = pos;

    if ((byte14 & 0xF) != 0) {
        int value;
        if (InfluenceValue(this, &value))
            CWalkingCells::Add((pos >> 4) & 0xFFF, pos >> 20, byte20 >> 4, value);
    }

    int idx = ListGroup(flag) + ((((pos >> 4) & 0xFFF) + (pos >> 20) * 0x40) * 5);
    uint16_t old = WALK_CELL_LISTS[idx].head;
    /* the new head: previous 0, next the old head */
    prevId = 0;
    nextId = old;
    WALK_CELL_LISTS[idx].head = id;
    if (old != 0)
        WALK_OBJECTS[old]->prevId = id;
    WALK_CELL_LISTS[idx].count = (int16_t)(WALK_CELL_LISTS[idx].count + 1);
}

/* 0x525ED0 (cdecl) */
void CWalking::Unregister(int pos)
{
    if ((flag & 0xDF) == 0)
        return;
    int stored = WALK_ID_POS[id];
    if (stored < 0)
        return;
    pos = stored;
    WALK_ID_POS[id] = -1;
    int x = (pos >> 4) & 0xFFF;

    if ((byte14 & 0xF) != 0) {
        int value;
        if (InfluenceValue(this, &value))
            CWalkingCells::Add(x, pos >> 20, byte20 >> 4, -value);
    }

    int idx = ListGroup(flag) + ((pos >> 20) * 0x40 + x) * 5;
    WALK_CELL_LISTS[idx].count = (int16_t)(WALK_CELL_LISTS[idx].count - 1);
    if (prevId == 0)
        WALK_CELL_LISTS[idx].head = nextId;
    else
        WALK_OBJECTS[prevId]->nextId = nextId;
    if (nextId != 0)
        WALK_OBJECTS[nextId]->prevId = prevId;
    prevId = 0xFFFF; /* not listed (the int at +0x1C is 0xFFFF) */
    nextId = 0;
}

/* 0x526040 (cdecl): listed when the int at +0x1C is not 0xFFFF */
void CWalking::UnregisterIfListed()
{
    if (((uint32_t)prevId | ((uint32_t)nextId << 16)) != 0xFFFF)
        Unregister(pos);
}

/* 0x526010 (cdecl) */
void CWalking::Reregister()
{
    if (((uint32_t)prevId | ((uint32_t)nextId << 16)) != 0xFFFF)
        Unregister(pos);
    Register(pos);
}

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
    if (target->goal >= 0)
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
void CWalking::SetPosition(int goalPos, int flags)
{
    int masked = flags & 0xFFF43060;
    if (goalPos >= 0) {
        goal = goalPos;
        cell20 = (goalPos >> 16) * (*(int *)0x006829A8) + (goalPos & 0xFFFF);
        SetState(8);
    } else {
        goal = -1;
        cell20 = 0;
        SetState(goalPos != -1 ? 1 : 0);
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

/* 0x523AD0 (thiscall, two arguments: pos, flags): the current position is pos. A walker in no job list (+0xBC
   is 0) sets its goal through the virtual slot 2 (pos, flags). A walker in a job list (0x523AF1): when its dword at
   +0x08 is 1 to 5, its goal is cleared through slot 2 with flags | 0x40000; otherwise nothing more. The dword at
   +0x08 is read as one dword, as the original does (the id word and the flag byte together). */
void CWalking::SetCurrent(int pos, int flags)
{
    this->pos = pos;
    if (linkHead == 0) {
        SetPosition(pos, flags); /* slot 2 */
        return;
    }
    int dword08 = State(); /* +0x08: the job state (see the comment above) */
    if (dword08 >= 1 && dword08 <= 5)
        SetPosition(-1, flags | 0x40000); /* slot 2 */
}

/* 0x523940 (thiscall, one argument): 1 when the cell's blocked bit (bit 0 of the byte at 0x681CF0) is clear */
int CWalking::CellFlagClear(int cell)
{
    return (~WALK_CELL_FLAGS[cell]) & 1;
}

/* 0x523960 (thiscall, one argument): 1 when the cell is blocked (bit 0 of 0x681CF0) or its word at 0x681E08 is 0 */
int CWalking::CellClosed(int cell)
{
    if ((WALK_CELL_FLAGS[cell] & 1) != 0)
        return 1;
    return WALK_CELL_COST[cell] == 0;
}

/* 0x5239A0 (thiscall, one argument): the low word at +4 of the 20-byte record of the walker index (the record number
   is the word at 0x9A4124[index]; the records start at 0x9040F8) */
int CWalking::RecordValue(int index)
{
    uint16_t rec = WALK_INDEX_RECORD[index];
    return *(uint32_t *)(WALK_RECORDS + rec * 20 + 4) & 0xFFFF;
}

/* 0x5239D0 (thiscall, one argument): the record number of a walker index (the word at 0x9A4124) */
int CWalking::RecordIndex(int index)
{
    return WALK_INDEX_RECORD[index];
}

/* 0x524BC0 (thiscall, no argument): the goal position (+0x10) */
int CWalking::Goal()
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
void CC_THISCALL S4R_CWalkingBase_SetPosition(game::movement::CWalking *self, int pos, int flags) { self->SetPosition(pos, flags); }
void CC_THISCALL S4R_CWalkingBase_SetFlagsAndAttach(game::movement::CWalking *self, game::movement::CWalking *target, int flags) { self->SetFlagsAndAttach(target, flags); }
void CC_THISCALL S4R_CWalkingBase_SetCurrent(game::movement::CWalking *self, int pos, int flags) { self->SetCurrent(pos, flags); }
int CC_THISCALL S4R_CWalkingBase_CellFlagClear(game::movement::CWalking *self, int cell) { return self->CellFlagClear(cell); }
int CC_THISCALL S4R_CWalkingBase_CellClosed(game::movement::CWalking *self, int cell) { return self->CellClosed(cell); }
int CC_THISCALL S4R_CWalkingBase_RecordValue(game::movement::CWalking *self, int index) { return self->RecordValue(index); }
int CC_THISCALL S4R_CWalkingBase_RecordIndex(game::movement::CWalking *self, int index) { return self->RecordIndex(index); }
int CC_THISCALL S4R_CWalkingBase_Goal(game::movement::CWalking *self) { return self->Goal(); }

/* cdecl thunks for the hooks */
game::movement::CWalking *CC_CDECL S4R_CWalking_Create(int kind, int arg) { return game::movement::CWalking::Create(kind, arg); }
void CC_CDECL S4R_CWalking_Register(game::movement::CWalking *self, int pos) { self->Register(pos); }
void CC_CDECL S4R_CWalking_Unregister(game::movement::CWalking *self, int pos) { self->Unregister(pos); }
void CC_CDECL S4R_CWalking_UnregisterIfListed(game::movement::CWalking *self) { self->UnregisterIfListed(); }
void CC_CDECL S4R_CWalking_Reregister(game::movement::CWalking *self) { self->Reregister(); }

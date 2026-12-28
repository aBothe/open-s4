/* game/movement/CWalking.hpp - the walking objects of the game (base of the CWalking* classes), see s4.h */
#ifndef S4R_CWALKING_HPP
#define S4R_CWALKING_HPP

#include "msvc6.h"
#include "game/simulation/ObjectProperties.hpp"
#include "game/map/MapPosition.hpp"
#include "game/map/CellIndex.hpp"
#include "WrapperTrace.hpp"

/* CWalking.cpp */

namespace msvc6 {
class OStream;
class IStream;
}

/* CWalking (RTTI, vtable 0x5F933C; its base CWalkingBase 0x5F937C). A walker is one 0xC0-byte object of the
   game's heap; the constructors zero everything after the vtable (the base has no constructor of its own).
   Only the members the rebuilt code uses are named. The fields +0x0C, +0x14 (high bits), +0x20 (low nibble)
   and +0x34 belong to the walker's job; their meaning is not known yet.
   Cells: a registered walker has its position at +0x18 (x in bits 4..15, y in bits 20..31). It is linked into
   the list of its cell and group (the table at 0x9A4690) through the walkers' ids: +0x1C is the previous one
   (0 = head of the list), +0x1E the next one (0 = none). Not listed: the int at +0x1C is 0xFFFF. */
namespace game {
namespace movement {

class CWalking {
public:
    /* 0x5257F0 (cdecl, two arguments): a walker of the kind, NULL for an unknown kind or when the allocation fails;
       kinds 0 and 1 take the argument, kinds 3 and 4 do not */
    static CWalking *Create(int kind, int arg);

    /* the common part of the constructors: zero the bytes after the vtable, store kind, id 1, the argument (the
       int at +0x34) and the vtable */
    static CWalking *Init(CWalking *self, void *vtbl, int kind, int arg);

    /* 0x525890 (cdecl, one argument: the stream; the caller pops it): the walker read from a save (CWalkingRead.cpp; the
       name is a guess); NULL when the factory gives none. Throws the invalid-map exception when the version is not 1. */
    static CWalking *ReadFromStream(msvc6::IStream &in);

    /* 0x525DA0 (cdecl): register at position pos (game/MapPosition.hpp: x the low word, y the high word, cells in bits 4..15 of each); a walker already listed is
       unregistered first */
    void Register(game::map::MapPosition pos);
    /* 0x525ED0 (cdecl): unregister from the position it was registered at */
    void Unregister(game::map::MapPosition pos);
    /* 0x526040 (cdecl): unregister if the walker is listed */
    void UnregisterIfListed();
    /* 0x526010 (cdecl): unregister if listed, then register at its own position (+0x18) */
    void Reregister();
    /* 0x526060 (cdecl, the walker and pos): the registry follows a walker that moved (see WalkRegistry::UpdateRegistration) */
    void UpdateRegistration(game::map::MapPosition pos);

    /* 0x523840 (fastcall): take the walker out of its job list; returns the list's new head (0 for none) */
    CWalking *Detach();
    /* 0x523A20 (thiscall, two arguments: pos, flags; slot 2 of all five vtables): the goal (pos; -1 for none) and the
       cell of the goal; sets the state (8 with a goal, 1 for another pos, 0 for -1) and the walker's flags. See CWalking.cpp */
    __attribute__((noinline)) void SetPosition(game::map::MapPosition pos, int flags);
    /* the job state: the dword at +0x08 (id, flag and pad0B are its low, middle and high bytes) */
    /* 0x523B20 (thiscall, two arguments: center, flags; ret 8): the walkers after this one in its job list go to
       the cells around center (see CWalking.cpp; the name is a guess) */
    void SpreadJob(int center, int flags);
    /* 0x523C90 (thiscall, one argument: pos; ret 4): CWalkingBase::GoalCheck, the state from the goal's record values */
    void GoalCheck(game::map::MapPosition pos);
    /* 0x523EA0 (thiscall, one argument: pos; ret 4; slot 3 of all five vtables): the walker's state machine, one state
       per call of up to 32 steps (see CWalking_Walk.cpp); returns the value the callers test */
    __attribute__((noinline)) int Walk(game::map::MapPosition pos);
    /* 0x524700 (thiscall, two arguments: pos, b; ret 8; slot 4 of the base vtable, kept by CWalkingNormal and CWalkingWorker):
       the neighbour scan, see CWalking_Scan.cpp */
    int Scan(game::map::MapPosition pos, int b);
    /* the cell of a packed position (x in the low word, y in the high word): y * the row width (0x6829A8) + x; a helper, not an original function */
    static game::map::CellIndex CellOf(game::map::MapPosition pos);
    /* the walker's virtual slot 5 (CellFlagClear), its low byte: non-zero when the cell is free */
    int CallCellFlagClear(int cell);
    /* virtual dispatchers of the other slots (the subclasses override them; the base bodies are the methods below).
       Each keeps the argument and return types of its call sites. */
    /* slot 2 (SetPosition; two arguments, ret 8). Slots 2, 3 and 13 have one body in the whole family (tools\vtcmp.py), so
       these three call the member; slots 4 to 7 and 15 to 17 are overridden and stay virtual */
    void CallSetPosition(int pos, int flags)
    {
        S4R_COUNT_WRAPPER(CWalking_SetPosition);
        if (S4R_WRAPPER_VIRTUAL(CWalking_SetPosition))
            reinterpret_cast<void (CC_THISCALL *)(void *, int, int)>(VFUNC(this, 2))(this, pos, flags);
        else
            SetPosition(game::map::MapPosition(pos), flags);
    }
    /* vtable slot 3 (Walk; thiscall, one stack argument (pos); ret 4; the raw eax, the callers read all of it) */
    int CallWalk(int pos)
    {
        S4R_COUNT_WRAPPER(CWalking_Walk);
        if (S4R_WRAPPER_VIRTUAL(CWalking_Walk))
            return reinterpret_cast<int (CC_THISCALL *)(void *, int)>(VFUNC(this, 3))(this, pos);
        return Walk(game::map::MapPosition(pos));
    }
    /* slot 4 (Scan), two arguments, ret 8 */
    int CallScan(int a, int b) { return ((int (CC_THISCALL *)(void *, int, int))VFUNC(this, 4))(this, a, b); }
    /* slot 6 (CellClosed): the raw result; the callers keep the low byte */
    int CallCellClosed(int cell) { return ((int (CC_THISCALL *)(void *, int))VFUNC(this, 6))(this, cell); }
    /* slot 7 (RecordValue) */
    int CallRecordValue(int index) { return ((int (CC_THISCALL *)(void *, int))VFUNC(this, 7))(this, index); }
    /* slot 13 (Priority), one argument */
    int CallPriority(int a)
    {
        S4R_COUNT_WRAPPER(CWalking_Priority);
        if (S4R_WRAPPER_VIRTUAL(CWalking_Priority))
            return reinterpret_cast<int (CC_THISCALL *)(void *, int)>(VFUNC(this, 13))(this, a);
        return Priority();
    }
    /* slot 15 (Kind), no argument */
    int CallKind() { return ((int (CC_THISCALL *)(void *))VFUNC(this, 15))(this); }
    /* slot 16 (RecordIndex) */
    int CallRecordIndex(int cell) { return ((int (CC_THISCALL *)(void *, int))VFUNC(this, 16))(this, cell); }
    /* slot 17 (Search), three arguments, ret 0xC */
    int CallSearch(int start, int goal, uint8_t *out)
    {
        return ((int (CC_THISCALL *)(void *, int, int, uint8_t *))VFUNC(this, 17))(this, start, goal, out);
    }
    /* 0x525A00 (thiscall, one argument: the stream; ret 4; slot 0 of all five vtables): the debug dump of the walker's fields,
       see CWalking_Dump.cpp */
    void Dump(msvc6::OStream &os);
    int State() const;
    void SetState(int value);
    /* 0x414250 (thiscall, one argument: pos; ret 4): the current position (+0x18) becomes the argument */
    void SetPos(game::map::MapPosition value);
    /* 0x4142B0 (thiscall, one argument: the count; ret 4): stepCount (+0x24) becomes the argument */
    void SetStepCount(int value);
    /* 0x414320 (thiscall, one argument: pos; ret 4): nextPos (+0x2C), the position Walk moves to next, becomes the argument */
    void SetNextPos(game::map::MapPosition value);
    /* 0x414310 (thiscall, one argument: the flags; ret 4): stateFlags (+0x30) becomes the argument */
    void SetStateFlags(int value);
    /* 0x524CC0 (thiscall, no argument; slot 8 of all five vtables): the next position (+0x2C) while the state is 6 or 9
       (the state dword compared as an unsigned value, so a state above 9 gives -1); -1 otherwise */
    __attribute__((noinline)) game::map::MapPosition PendingNextPos() const;
    /* vtable slot 8 (PendingNextPos 0x524CC0; the same body in all five vtables, vtcmp: DIRECT), called directly; returns the
       position as an int (the callers read eax). The vtable route is kept for S4REBUILD_SKIP of the wrapper. */
    int CallPendingNextPos()
    {
        S4R_COUNT_WRAPPER(CWalking_PendingNextPos);
        if (S4R_WRAPPER_VIRTUAL(CWalking_PendingNextPos))
            return reinterpret_cast<int (CC_THISCALL *)(void *)>(VFUNC(this, 8))(this);
        return static_cast<int>(PendingNextPos());
    }
    /* 0x524BD0 (thiscall, one argument; slot 13 of all five vtables, ret 4; the argument is not read): the state
       dependent value: the state plus 1 for states 0 to 5, for state 6 the distance (x and y of the goal and of the
       waypoint +0x28 when the next position +0x2C is the goal, else of the next position) as (min(d, 14) + 1) << 4 or
       << 8, for states 7, 8 and 9 the values 0x1000, 0x2000 and 0x4000, otherwise 0. The name is a guess */
    __attribute__((noinline)) int Priority() const;
    /* 0x524D00 (thiscall, three arguments: from, to, and a third one the original never reads; ret 0xC; slot 9 of all
       five vtables): when the record values of the two cells differ and the one of from is not 0, FindPath (0x518730)
       from to to with the flags +0x30 | 0x40 gives the first position of its result (when it found a path); otherwise
       to. */
    game::map::MapPosition NextStep(int from, int to);

    /* 0x523AA0 (thiscall, two arguments: target, flags): the goal is set to none through the virtual slot 2
       (0x523A20, the same function in all five tables), then the walker is attached to target (AttachTo) */
    void SetFlagsAndAttach(CWalking *target, int flags);
    /* 0x523AD0 (thiscall, two arguments: pos, flags): the current position becomes pos; a walker in no job list
       (+0xBC is 0) sets its goal through the virtual slot 2; in a job list a state 1 to 5 walker gets goal -1 with
       flag 0x40000 (0x523AF1) */
    void SetCurrent(game::map::MapPosition pos, int flags);
    /* 0x523940 (thiscall, one argument): 1 when the cell's blocked bit (bit 0 of the byte at 0x681CF0) is clear */
    int CellFlagClear(int cell);
    /* 0x523960 (thiscall, one argument): 1 when the cell is blocked (bit 0 of 0x681CF0) or its word at 0x681E08 is 0 */
    int CellClosed(int cell);
    /* 0x5239A0 (thiscall, one argument): the sector of the TileRecord of the walker index (
       the record number from the word at 0x9A4124) */
    int RecordValue(int index);
    /* 0x5239D0 (thiscall, one argument): the record number of a walker index (the word at 0x9A4124) */
    int RecordIndex(int index);
    /* 0x5239F0 (thiscall, no argument): the low nibble of the walker's arg (+0x34); the worker's CellFlagClear compares it
       with the low nibble of a record */
    int ArgLowNibble() const;
    /* 0x524BC0 (thiscall, no argument): the goal position (+0x10), -1 for none */
    game::map::MapPosition Goal();
    /* 0x5238E0 (thiscall, one argument): make this walker a member of the job list of target, after target.
       Detaches it first (virtual slot 12) and takes the kind of the target (virtual slot 15) */
    void AttachTo(CWalking *target);
    /* 0x5237A0 (fastcall): the base destructor; sets the vtable to CWalkingBase while it detaches */
    void DestroyBase();
    /* 0x523820 (thiscall, one argument): the deleting destructor; frees the object when bit 0 of flags is set */
    void *DeletingDestructor(int flags);
    /* 0x523800 (thiscall, one argument): the deleting destructor of the abstract CWalking (vtable 0x5F933C): sets
       that vtable and frees when bit 0 of flags is set; it does not detach (no walker of this type exists) */
    void *AbstractDeletingDestructor(int flags);
    /* 0x5237F0 (thiscall, no arguments; ret 0): stores the abstract CWalking vtable (0x5F933C) only, with no zeroing. The one
       caller seen is a jmp at 0x5BAD23 (not decoded). */
    void SetVtableOnly();

    /* The fields of +0x00 to +0x20 are the properties (ObjectProperties.hpp), the first member: the registry's view
       (ObjectProperties.hpp lists the bytes ObjectBase uses for other meanings: SHARED BY TWO TYPES, USED DIFFERENTLY)
       and the named fields are the same bytes. */
    union {
        simulation::ObjectProperties hdr;   /* +0x00: the registry's view of the walker */
        struct {
        void     *vtbl;          /* +0x00 */
        int       kind;          /* +0x04 */
        uint16_t  id;            /* +0x08: the low word of the job state (State()); the registry (0x525DA0) reads it as the index in the object table */
        uint8_t   flag;          /* +0x0A: the third byte of the state dword (the kind byte of the object table, the original's guess) */
        uint8_t   pad0B;         /* +0x0B: the fourth byte of the state dword */
        union {
            struct {
                uint16_t  word0C;        /* +0x0C: an index into the tables 0x9A4174 (flag 2 or 4 set) or 0x9B8B90 (flag 1 set) */
                uint8_t   pad0E[0x10 - 0x0E];
            };
            int direction;       /* +0x0C as a dword: the direction (0..5) the scans' default choice sets and keeps (the same bytes) */
        };
        game::map::MapPosition goal;          /* +0x10: the goal position, -1 for none (set by the setter 0x523A20; Detach stores the current position here) */
        union {
            uint8_t byte14;      /* +0x14: its low nibble decides whether the cell's influence is changed */
            game::map::MapPosition goal14; /* +0x14 as a dword: SetPosition stores the goal here too */
        };
        game::map::MapPosition pos;   /* +0x18 */
        union {
            struct {
                uint16_t prevId; /* +0x1C */
                uint16_t nextId; /* +0x1E */
            };
            game::map::MapPosition scanTarget; /* +0x1C as a dword: the scans' target cell (-1 for none; the same bytes as the list ids) */
            int scanTargetValue; /* +0x1C: scanTarget as the packed int the scans test and write */
        };
        union {
            uint8_t playerAndRace;      /* +0x20: its high nibble is the group of the influence */
            int     cell20;      /* +0x20 as a dword: SetPosition stores the goal's cell index here */
        };
        };
    };
    int       stepCount;     /* +0x24: counted by the state machine (0x523F3F); SetPosition clears it */
    game::map::MapPosition waypoint;      /* +0x28: the cell of the next step (Walk sets it from the back-step directions) */
    game::map::MapPosition nextPos;       /* +0x2C: the position Walk moves to next (taken from the path ring) */
    int       stateFlags;    /* +0x30: the walker's flags (+0x34) with the goal's flags, as SetPosition stores them */
    int       arg;           /* +0x34 */
    int       shipCounter;   /* +0x38: the count of the ship's checks in Walk (the kind 4 path) */
    int       word3C;        /* +0x3C: not used by the rebuilt walker code; the dump (0x525A00) writes it */
    int       word40;        /* +0x40: the same */
    int       jobSpreadPosition; /* +0x44: the position the job list spreads from (SpreadJob); cleared by SetPosition; Walk sets it to -1 (a big job) or to the position summed from the back-step */
    int       pathGoal;      /* +0x48: the first position of the path FindPath writes (Walk's result buffer starts here) */
    uint8_t   pad4C[0x54 - 0x4C];
    int       pathCount;     /* +0x54: the number of entries left in the path ring */
    int       pathIndex;     /* +0x58: the 4-bit index of the path ring's next entry */
    int       pathRing[16];  /* +0x5C: the path ring: the positions the walker visits in order */
    uint8_t   pathFlag;      /* +0x9C: a flag of the path (Walk checks it with pathCount) */
    uint8_t   pad9D[0xA0 - 0x9D];
    uint8_t   backCount;     /* +0xA0: the search's direction buffer (its count) */
    uint8_t   backIndex;     /* +0xA1: the buffer's 4-bit ring index */
    uint8_t   backDirs[16];  /* +0xA2: the directions (0..5) of the search's path, in the ring */
    uint8_t   padB2[0xB4 - 0xB2];
    /* the job list (names are guesses): the walkers of one job are linked in a ring-less list; linkHead is the
       first one and is 0 in the first one itself (0x523840 / 0x5238E0) */
    CWalking *linkPrev;      /* +0xB4 */
    CWalking *linkNext;      /* +0xB8 */
    CWalking *linkHead;      /* +0xBC */
};

static_assert(sizeof(CWalking) == 0xC0, "walker size");
static_assert(offsetof(CWalking, hdr) == 0, "hdr is the first member");
static_assert(offsetof(CWalking, goal) == 0x10, "goal");
static_assert(offsetof(CWalking, linkPrev) == 0xB4, "linkPrev");
static_assert(offsetof(CWalking, linkNext) == 0xB8, "linkNext");
static_assert(offsetof(CWalking, linkHead) == 0xBC, "linkHead");
static_assert(offsetof(CWalking, kind) == 0x04, "kind");
static_assert(offsetof(CWalking, id) == 0x08, "id");
static_assert(offsetof(CWalking, flag) == 0x0A, "flag");
static_assert(offsetof(CWalking, word0C) == 0x0C, "word0C");
static_assert(offsetof(CWalking, direction) == 0x0C, "direction");
static_assert(offsetof(CWalking, scanTargetValue) == 0x1C, "scanTargetValue");
static_assert(offsetof(CWalking, byte14) == 0x14, "byte14");
static_assert(offsetof(CWalking, pos) == 0x18, "pos");
static_assert(offsetof(CWalking, prevId) == 0x1C, "prevId");
static_assert(offsetof(CWalking, nextId) == 0x1E, "nextId");
static_assert(offsetof(CWalking, playerAndRace) == 0x20, "playerAndRace");
static_assert(offsetof(CWalking, arg) == 0x34, "arg");
static_assert(offsetof(CWalking, pad0B) == 0x0B, "pad0B");
static_assert(offsetof(CWalking, goal14) == 0x14, "goal14");
static_assert(offsetof(CWalking, pos) == 0x18, "pos (after the union)");
static_assert(offsetof(CWalking, cell20) == 0x20, "cell20");
static_assert(offsetof(CWalking, stepCount) == 0x24, "stepCount");
static_assert(offsetof(CWalking, stateFlags) == 0x30, "stateFlags");
static_assert(offsetof(CWalking, word3C) == 0x3C, "word3C");
static_assert(offsetof(CWalking, word40) == 0x40, "word40");
static_assert(offsetof(CWalking, jobSpreadPosition) == 0x44, "jobSpreadPosition");
static_assert(offsetof(CWalking, waypoint) == 0x28, "waypoint");
static_assert(offsetof(CWalking, nextPos) == 0x2C, "nextPos");
static_assert(offsetof(CWalking, shipCounter) == 0x38, "shipCounter");
static_assert(offsetof(CWalking, pathGoal) == 0x48, "pathGoal");
static_assert(offsetof(CWalking, pathCount) == 0x54, "pathCount");
static_assert(offsetof(CWalking, pathIndex) == 0x58, "pathIndex");
static_assert(offsetof(CWalking, pathRing) == 0x5C, "pathRing");
static_assert(offsetof(CWalking, pathFlag) == 0x9C, "pathFlag");
static_assert(offsetof(CWalking, backCount) == 0xA0, "backCount");
static_assert(offsetof(CWalking, backIndex) == 0xA1, "backIndex");
static_assert(offsetof(CWalking, backDirs) == 0xA2, "backDirs");

}
}

game::movement::CWalking *CC_CDECL S4R_CWalking_Create(int kind, int arg);
game::movement::CWalking *CC_CDECL S4R_CWalking_ReadFromStream(msvc6::IStream *stream); /* 0x525890 */
void CC_CDECL S4R_CWalking_Register(game::movement::CWalking *self, int pos);
void CC_CDECL S4R_CWalking_Unregister(game::movement::CWalking *self, int pos);
void CC_CDECL S4R_CWalking_UnregisterIfListed(game::movement::CWalking *self);
void CC_CDECL S4R_CWalking_Reregister(game::movement::CWalking *self);
void CC_CDECL S4R_CWalking_UpdateRegistration(game::movement::CWalking *self, int pos);
game::movement::CWalking *CC_FASTCALL S4R_CWalkingBase_Detach(game::movement::CWalking *self);
void CC_THISCALL S4R_CWalkingBase_AttachTo(game::movement::CWalking *self, game::movement::CWalking *target);
void CC_FASTCALL S4R_CWalkingBase_DestroyBase(game::movement::CWalking *self);
void *CC_THISCALL S4R_CWalkingBase_DeletingDestructor(game::movement::CWalking *self, int flags);
void *CC_THISCALL S4R_CWalking_AbstractDeletingDestructor(game::movement::CWalking *self, int flags);
void CC_THISCALL S4R_CWalking_SetVtableOnly(game::movement::CWalking *self);
void CC_THISCALL S4R_CWalking_SetPos(game::movement::CWalking *self, int value);
void CC_THISCALL S4R_CWalking_SetStepCount(game::movement::CWalking *self, int value);
void CC_THISCALL S4R_CWalking_SetNextPos(game::movement::CWalking *self, int value);
void CC_THISCALL S4R_CWalking_SetStateFlags(game::movement::CWalking *self, int value);
int CC_THISCALL S4R_CWalkingBase_SetPosition(game::movement::CWalking *self, int pos, int flags);
void CC_THISCALL S4R_CWalkingBase_SpreadJob(game::movement::CWalking *self, int center, int flags);
void CC_THISCALL S4R_CWalkingBase_GoalCheck(game::movement::CWalking *self, int pos);
int CC_THISCALL S4R_CWalkingBase_Walk(game::movement::CWalking *self, int pos);
void CC_THISCALL S4R_CWalkingBase_SetFlagsAndAttach(game::movement::CWalking *self, game::movement::CWalking *target, int flags);
void CC_THISCALL S4R_CWalkingBase_SetCurrent(game::movement::CWalking *self, int pos, int flags);
int CC_THISCALL S4R_CWalkingBase_Scan(game::movement::CWalking *self, int pos, int b);
void CC_THISCALL S4R_CWalkingBase_Dump(game::movement::CWalking *self, msvc6::OStream *os);
int CC_THISCALL S4R_CWalkingBase_Search(game::movement::CWalking *self, int start, int goal, uint8_t *out);
int CC_THISCALL S4R_CWalkingWorker_Search(game::movement::CWalking *self, int start, int goal, uint8_t *out);
int CC_THISCALL S4R_CWalkingBase_CellFlagClear(game::movement::CWalking *self, int cell);
int CC_THISCALL S4R_CWalkingBase_CellClosed(game::movement::CWalking *self, int cell);
int CC_THISCALL S4R_CWalkingBase_RecordValue(game::movement::CWalking *self, int index);
int CC_THISCALL S4R_CWalkingBase_RecordIndex(game::movement::CWalking *self, int index);
int CC_THISCALL S4R_CWalkingBase_Goal(game::movement::CWalking *self);
int CC_THISCALL S4R_CWalkingBase_ArgLowNibble(game::movement::CWalking *self);
int CC_THISCALL S4R_CWalkingBase_PendingNextPos(game::movement::CWalking *self);
int CC_THISCALL S4R_CWalkingBase_Priority(game::movement::CWalking *self, int unused);
int CC_THISCALL S4R_CWalkingBase_NextStep(game::movement::CWalking *self, int from, int to, int unused);

#endif

/* game/movement/CWalking.hpp - the walking objects of the game: the abstract base of the walker classes, see s4.h */
#ifndef S4R_CWALKING_HPP
#define S4R_CWALKING_HPP

#include "msvc6.h"
#include "game/simulation/ObjectProperties.hpp"
#include "game/map/MapPosition.hpp"
#include "game/map/CellIndex.hpp"

/* CWalking.cpp */

namespace io::stream { class TextReader; class TextWriter; }

/* CWalking (RTTI, vtable 0x5F933C, abstract: no walker has this type). The class chain is CWalking, CWalkingBase (0x5F937C,
   abstract: Kind is pure), and the four kinds CWalkingNormal, CWalkingWorker, CWalkingCatapult and CWalkingShip, which
   derive from CWalkingBase (CWalkingBase.hpp). A walker is one 0xC0-byte object of the game's heap; the constructor zeroes
   everything after the vptr (the vptr is the first dword, the compiler's). The vtable is in slot order: the virtual
   methods are declared in the exe's order (tools\vtcmp.py), the virtual destructor is slot 14. The exe's slot 14 takes one
   argument (the flags; bit 0 frees), which is the MSVC scalar deleting destructor of the virtual destructor.
   Only the members the rebuilt code uses are named. The fields +0x0C, +0x14 (high bits), +0x20 (low nibble)
   and +0x34 belong to the walker's job; their meaning is not known yet.
   Cells: a registered walker has its position at +0x18 (x in bits 4..15, y in bits 20..31). It is linked into
   the list of its cell and group (the table at 0x9A4690) through the walkers' ids: +0x1C is the previous one
   (0 = head of the list), +0x1E the next one (0 = none). Not listed: the int at +0x1C is 0xFFFF. */
namespace game {
namespace movement {

class CWalking {
public:
    /* the common part of the constructors (the subclasses' constructors call it): zeroes the bytes after the vptr, stores the
       kind, id 1 and the argument (the int at +0x34). The vptr is stored by the C++ constructors. */
    CWalking(int kind, int arg);

    /* 0x5257F0 (cdecl, two arguments): a walker of the kind, NULL for an unknown kind or when the allocation fails;
       kinds 0 and 1 take the argument, kinds 3 and 4 do not */
    static CWalking *Create(int kind, int arg);

    /* 0x525890 (cdecl, one argument: the stream; the caller pops it): the walker read from a save (CWalkingRead.cpp; the
       name is a guess); NULL when the factory gives none. Throws the invalid-map exception when the version is not 1. */
    static CWalking *ReadFromStream(io::stream::TextReader &in);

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

    /* the registry's view of the walker: its first 8 bytes are the vptr and the kind, which the registry does not read */
    simulation::ObjectProperties &Properties() { return *reinterpret_cast<simulation::ObjectProperties *>(this); }

    /* the cell of a packed position (x in the low word, y in the high word): y * the row width (0x6829A8) + x; a helper, not an original function */
    static game::map::CellIndex CellOf(game::map::MapPosition pos);

    /* the job state: the dword at +0x08 (id, flag and pad0B are its low, middle and high bytes) */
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
    /* 0x5239F0 (thiscall, no argument): the low nibble of the walker's arg (+0x34); the worker's CellFlagClear compares it
       with the low nibble of a record */
    int ArgLowNibble() const;

    /* ---- the virtual methods, in the exe's vtable order (slot = position) ---- */

    /* slot 0 (0x525A00 in CWalkingBase; thiscall, one argument: the stream; ret 4): the debug dump of the walker's fields */
    virtual void Dump(io::stream::TextWriter &os) = 0;
    /* slot 1 (0x523AA0; thiscall, two arguments: target, flags; ret 8): the goal is set to none through slot 2, then the walker is
       attached to target */
    virtual void SetFlagsAndAttach(CWalking *target, int flags) = 0;
    /* slot 2 (0x523A20; thiscall, two arguments: pos, flags; ret 8): the goal (pos; -1 for none) and the cell of the goal; sets the
       state (8 with a goal, 1 for another pos, 0 for -1) and the walker's flags. Returns the goal in eax (the exe's result). */
    virtual int SetPosition(game::map::MapPosition pos, int flags) = 0;
    /* slot 3 (0x523EA0; thiscall, one argument: pos; ret 4): the walker's state machine, one state per call of up to 32 steps;
       returns the value the callers test */
    virtual int Walk(game::map::MapPosition pos) = 0;
    /* slot 4 (thiscall, two arguments: pos, b; ret 8): the neighbour scan */
    virtual int Scan(game::map::MapPosition pos, int b) = 0;
    /* slot 5 (thiscall, one argument: cell; ret 4): the cell is free for the walker (its low byte is used) */
    virtual int CellFlagClear(int cell) = 0;
    /* slot 6 (thiscall, one argument: cell; ret 4): the raw result; the callers keep the low byte */
    virtual int CellClosed(int cell) = 0;
    /* slot 7 (thiscall, one argument: index; ret 4): the record value of the index */
    virtual int RecordValue(int index) = 0;
    /* slot 8 (0x524CC0; thiscall, no argument; ret 0): the next position (+0x2C) while the state is 6 or 9 (the state dword
       compared as an unsigned value, so a state above 9 gives -1); -1 otherwise */
    virtual int PendingNextPos() const = 0;
    /* slot 9 (0x524D00; thiscall, three arguments: from, to, and a third one the original never reads; ret 0xC): when the record
       values of the two cells differ and the one of from is not 0, FindPath (0x518730) from to to with the flags +0x30 | 0x40 gives
       the first position of its result (when it found a path); otherwise to. */
    virtual int NextStep(int from, int to, int unused) = 0;
    /* slot 10 (0x523AD0; thiscall, two arguments: pos, flags; ret 8): the current position becomes pos; a walker in no job list
       sets its goal through slot 2; a walker in a job list of state 1 to 5 gets goal -1 with flag 0x40000 */
    virtual void SetCurrent(game::map::MapPosition pos, int flags) = 0;
    /* slot 11 (0x524BC0; thiscall, no argument): the goal position (+0x10), -1 for none */
    virtual int Goal() = 0;
    /* slot 12 (0x523840; fastcall, no argument): take the walker out of its job list; returns the list's new head (0 for none) */
    virtual CWalking *Detach() = 0;
    /* slot 13 (0x524BD0; thiscall, one argument; ret 4): the state dependent value (the argument is not read by the original) */
    virtual int Priority(int unused) = 0;
    /* slot 14: the virtual destructor (MSVC scalar deleting destructor; the exe's slot takes the flags, see DeletingDestructor) */
    virtual ~CWalking();
    /* slot 15 (thiscall, no argument): the kind of the walker */
    virtual int Kind() = 0;
    /* slot 16 (thiscall, one argument: cell; ret 4): the record index of the cell */
    virtual int RecordIndex(int index) = 0;
    /* slot 17 (thiscall, three arguments: start, goal, out; ret 0xC): the search of the walker's path; returns the byte result */
    virtual int Search(int start, int goal, uint8_t *out) = 0;

    /* ---- non-virtual forwards of the slots: the callers keep their names and argument types ---- */

    /* slot 2 (SetPosition), two arguments */
    void CallSetPosition(int pos, int flags) { SetPosition(game::map::MapPosition(pos), flags); }
    /* slot 3 (Walk), one argument; the raw eax */
    int CallWalk(int pos) { return Walk(game::map::MapPosition(pos)); }
    /* slot 4 (Scan), two arguments, ret 8 */
    int CallScan(int a, int b) { return Scan(game::map::MapPosition(a), b); }
    /* slot 5 (CellFlagClear): a bool in al; the original tests al */
    int CallCellFlagClear(int cell) { return CellFlagClear(cell) & 0xFF; }
    /* slot 6 (CellClosed): the raw result; the callers keep the low byte */
    int CallCellClosed(int cell) { return CellClosed(cell); }
    /* slot 7 (RecordValue) */
    int CallRecordValue(int index) { return RecordValue(index); }
    /* slot 8 (PendingNextPos); returns the position as an int (the callers read eax) */
    int CallPendingNextPos() { return PendingNextPos(); }
    /* slot 13 (Priority), one argument */
    int CallPriority(int a) { return Priority(a); }
    /* slot 15 (Kind), no argument */
    int CallKind() { return Kind(); }
    /* slot 16 (RecordIndex) */
    int CallRecordIndex(int cell) { return RecordIndex(cell); }
    /* slot 17 (Search), three arguments, ret 0xC */
    int CallSearch(int start, int goal, uint8_t *out) { return Search(start, goal, out); }

    /* the fields of +0x04 onwards: the registry's view (Properties()) starts at the vptr, see its comment; the named
       fields are the same bytes. */
    int       kind;          /* +0x04: the kind (0 normal, 1 worker, 3 catapult, 4 ship; set by the constructor) */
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
static_assert(offsetof(CWalking, kind) == 0x04, "kind");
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

/* the hooks of the CWalking members (the cdecl and thiscall entries of the exe's functions) */
game::movement::CWalking *CC_CDECL S4R_CWalking_Create(int kind, int arg);
game::movement::CWalking *CC_CDECL S4R_CWalking_ReadFromStream(io::stream::TextReader *stream); /* 0x525890 */
void CC_CDECL S4R_CWalking_Register(game::movement::CWalking *self, int pos);
void CC_CDECL S4R_CWalking_Unregister(game::movement::CWalking *self, int pos);
void CC_CDECL S4R_CWalking_UnregisterIfListed(game::movement::CWalking *self);
void CC_CDECL S4R_CWalking_Reregister(game::movement::CWalking *self);
void CC_CDECL S4R_CWalking_UpdateRegistration(game::movement::CWalking *self, int pos);
void CC_THISCALL S4R_CWalking_SetPos(game::movement::CWalking *self, int value);
void CC_THISCALL S4R_CWalking_SetStepCount(game::movement::CWalking *self, int value);
void CC_THISCALL S4R_CWalking_SetNextPos(game::movement::CWalking *self, int value);
void CC_THISCALL S4R_CWalking_SetStateFlags(game::movement::CWalking *self, int value);

#endif

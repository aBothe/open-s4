/* game/roles/IBuildingRole.hpp - the building role interface (RTTI IBuildingRole, vtable 0x5C4244), the shared layer of the building
   roles (game/roles/buildings/ derives from it). The building object (CBuilding, game/objects/CBuilding.hpp) holds the role at +0x58.
   The role has no C++ virtuals: the vptr at +0x00 is stored by the class (0x41CFB0), the slots are called through VFUNC.

   Vtable slots (index = offset / 4), the ones rebuilt here:
     1  0x429070  debug dump to the ostream (Dump)  2  0x41CFB0  scalar deleting destructor
     4  0x429E00  base step (BaseStep)               9  0x41CEC0  no-op          12  0x41CED0  no-op
    15  0x41CEE0  returns false                     16  0x41CEF0  calls slot 14
    18  0x41CF80  no-op                             19  0x41CF90  calls slot 18, returns true
    20  0x42A630  init (Init)                       21  0x41CF00  calls slot 20 with targetId
    24  0x429800  deposit goods (DepositGoods)      25  0x429670  release target (ReleaseTarget)
    27  0x4297D0  scaled count (ScaledCount)        29  0x42A680  no-op          31  0x41CF10  no-op
    30  0x429520  acquire target (AcquireTarget)      26  0x429A50  candidate search (SearchCandidate)
   Also rebuilt: the base part of slot 8 (0x4295A0, BaseSlot8; the SEH frame without a try level is not reproduced).
   Kept original: slot 0 (ObjectBase::StampValue, 0x40C510); the pure stub 0x5B037A in the other slots;
   the header call 0x408740 inside the dump (it runs slot 0 and writes the stream's first part).

   Fields, from the base step 0x429E00, the slots above and the dump 0x429070 (the dump's order gives the printed type of
   each field). The names come from the use; the meaning of the job and sound parts is a guess (see the field comments). */
#ifndef S4R_IBUILDINGROLE_HPP
#define S4R_IBUILDINGROLE_HPP

#include "msvc6.h"
#include "msvc6_stream.h"
#include "game/objects/DrawRecord.hpp"
#include "game/buildings/BuildingFootprint.hpp"

/* IBuildingRole.cpp */

namespace game {
namespace simulation {
class CBuilding;
class ObjectBase;
}
}

namespace game {
namespace roles {

class IBuildingRole {
public:
    static int32_t &BaseImageTick() { return GAME_VAR(int32_t, EXE_ADDRESS(0x0072C27C)); } /* guess: the tick of the last base image step (0x0072C27C, int32 use) */
    static uint8_t &BaseImagesReady() { return GAME_VAR(uint8_t, EXE_ADDRESS(0x0072C278)); } /* bit 0: the base images are stored (guess) */
    static int32_t &BaseImageFrames() { return GAME_VAR(int32_t, EXE_ADDRESS(0x0072C274)); } /* the frame count of the base images (from S4R_GfxObjectFrames) */
    static int32_t &BaseImageFrame() { return GAME_VAR(int32_t, EXE_ADDRESS(0x0072C280)); } /* the current base image frame (guess) */
    /* the vtable of the interface (RTTI IBuildingRole); the constructor stores it and the building roles' destructor bodies store it again */
    static inline const uintptr_t kVtable = EXE_ADDRESS(0x005C4244);

    /* one job of the building, eight bytes, ten of them at +0x4C: the job id (the second argument of the graphics job count
       0x586140) and the counter of the job's cycle */
    struct Job {
        uint32_t job;       /* +0x00 of the entry: the job id */
        uint32_t counter;   /* +0x04 of the entry: the counter, wraps at the job's count */
    };

    /* one sound entry of the building, 0x14 bytes, ten of them at +0x9C. Fields by the base step's offsets */
    struct SoundSlot {
        uint8_t  active;       /* +0x00: nonzero when the entry runs */
        uint8_t  counter;      /* +0x01: countdown (mode 1) or cycle counter (mode 2) */
        uint8_t  mode;         /* +0x02: 0, 1 or 2: how the job counter advances */
        uint8_t  base;         /* +0x03: the base of the random delay (mode 1) */
        uint32_t job;          /* +0x04: a graphics job id (0x586140), set and read by the dark mushroom farm */
        uint8_t  limit;       /* +0x08: the job count limit (mode 1 and 2), set by the activation */
        uint8_t  rate;         /* +0x09: the rate counter of the kinds 0 and 1 (every third step) */
        char     pad0A[2];
        uint32_t soundId;      /* +0x0C: the sound played (the count of the entry; 0 = none) */
        uint8_t  chance;       /* +0x10: percent chance of the sound (100 = always) */
        uint8_t  trigger;      /* +0x11: the job counter value that plays the sound */
        char     pad12[2];
    };

    /* 0x41CFB0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Sets the vptr to
       0x5C4244; with bit 0 of the flags the block is freed (0x5AFEF6, cdecl). Returns the object. */
    IBuildingRole *ScalarDeleting(unsigned flags);

    /* 0x41E7C0 (thiscall, no arguments; ret 0): the constructor body of the interface. It stores the vptr 0x5C4244 at +0x00 and nothing
       else; the building roles' constructors call it first (the caller at 0x41E7A3). */
    void SetVtableOnly();

    /* 0x429070 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump of the role's fields to the stream */
    void Dump(msvc6::OStream &stream);

    /* 0x428D70 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor of the base role. It reads
       the version (4) and the fields in the order of Dump. Writes the dword at +0x178 (past this class; see the .cpp). */
    IBuildingRole *LoadFromStream(msvc6::IStream &stream);

    /* 0x429E00 (thiscall, one argument: the building; ret 4): virtual slot 4, the base step of all the building roles.
       It takes the ticks since the last step (the building's dword at +0x2C), then runs the ten sound entries, then the
       level part of the role (the level, the cycle and the extra sound). */
    void BaseStep(game::simulation::CBuilding *building);

    /* 0x42A630 (thiscall, one argument, unused; ret 4): virtual slot 20, the init. Sets active = 1, flag05 = 0 and targetId = 0,
       calls RegisterForLogicUpdate(1) on the object of ownerId, then hasTarget = 0. */
    void Init();

    /* 0x429520 (thiscall, one argument: the building; ret 4): virtual slot 30. True when targetId is set already. Otherwise the
       cell of the building's point (CellRecordHighWord) gives an eco sector entry (0x7798A4), which 0x49B9B0 answers with the
       target for the building's id and the signed byte +0x1DE of the type record (the view TypedBuildingRole). The answer goes to
       targetId; with none, the building is registered for the logic update with 0x1F and the result is false. The name is a guess. */
    bool AcquireTarget(game::simulation::CBuilding *building);

    /* 0x429670 (thiscall, one argument: the object; ret 4): virtual slot 25. Does nothing when targetId is 0. When the target's
       position equals the owner's position (ownerId), it looks for a settler cell (0x457F10 on the settler manager) near the
       owner's point48, then near the argument's position, and sends the target the packed cell through its virtual slot 13.
       Then the target's flags get 0x100 and lose 0x8000 and 0x80000, and targetId becomes 0. The name is a guess. */
    void ReleaseTarget(game::simulation::ObjectBase *obj);

    /* 0x429800 (thiscall, one argument: the building; ret 4): virtual slot 24. Deposits goods around the building's position with
       the pile manager (0x41B6F0, DepositNear): three runs of the kinds 7, 0x20 and 0xE, each counted by a signed byte of the type
       record (+3, +2, +4, divided by two) and sent in batches of eight. The name is a guess. */
    void DepositGoods(game::simulation::CBuilding *building);

    /* 0x4295A0 (thiscall, no arguments; ret 0): the base part of virtual slot 8 (CTradingBuildingRole::Slot8 and
       CStorageBuildingRole::Slot8 run it by address first). Toggles bit 0x1000 of the owner's flags and sends the owner the
       CEntityEvent 7 or 8 through its vtable slot 31 (0x7C). The name is a guess from the use. */
    void BaseSlot8();

    /* 0x4297D0 (thiscall, one argument: n; ret 4): virtual slot 27. 0 for n <= 0, else (n - 5) / 2 when that is positive, else 1 */
    static int ScaledCount(int n);

    /* 0x429A50 (thiscall, two arguments: the building, n; ret 8; the result is al): virtual slot 26, shared by the building roles.
       Searches the ring of cells around the building's point (+0x50) for a candidate: the ring offsets come from the table at
       0x66E6EC (dx) and 0x66E6ED (dy, 4-byte stride), the offsets of the entry n of the row picked by the type record (ox, oy).
       Two passes over the pair n (word at +0x14 + 4n, the cursor; the limit at +0x16 + 4n): pass 0 walks 75 offsets from the
       cursor, pass 1 50 from the limit; the cursor moves on by the steps taken. A candidate cell (cx, cy) must lie in the map
       and have the building's eco sector at (cx + ox, cy + oy); the callback at +0x20 (cdecl, (cx, cy, 0)) then answers: a
       positive value is stored in candidateValue, zero rejects the cell, a negative value is accepted when the sector still matches.
       candidatePosition gets the packed position (cx + ox, cy + oy). When nothing is found and both cursors of the pair 0 wrap past the
       count of the type record (0x66E5BE), the first wrap sets searchWrapPending and the second one shows a message to the local player.
       The name is a guess. The EH frame is not reproduced (the listing has none). */
    bool SearchCandidate(game::simulation::CBuilding *building, int n);

    /* the pair n of the search: its cursor (the word at +0x14 + 4n) and its limit (the word at +0x16 + 4n); pair 0 is searchCursor0 and
       searchLimit0, pair 1 is searchCursor1 and searchLimit1 */
    uint16_t &PairStart(int n);
    uint16_t &PairLimit(int n);

    /* the fields */
    void     *vtable;            /* +0x00: the vptr of IBuildingRole (0x5C4244), stored by ScalarDeleting */
    uint8_t   active;            /* +0x04: set to 1 by Init (the role runs); printed by the dump */
    uint8_t   flag05;            /* +0x05: cleared by Init; printed by the dump */
    uint16_t  ownerId;           /* +0x06: the object id of the building the role serves (index of the object table) */
    uint16_t  targetId;          /* +0x08: the id of the object the role works on (0 = none) */
    int16_t   ticks;             /* +0x0A: the ticks since the last base step (16 bits; the dump prints it as signed) */
    uint16_t  candidateValue;            /* +0x0C: printed by the dump; SearchCandidate sets it to the callback's value (0 when negative) */
    char      pad0E[0x10 - 0x0E];
    int32_t   candidatePosition;           /* +0x10: the packed position of the candidate found by SearchCandidate */
    uint16_t  searchCursor0;            /* +0x14: pair 0 cursor of SearchCandidate (printed by the dump) */
    uint16_t  searchLimit0;            /* +0x16: pair 0 limit of SearchCandidate (printed by the dump) */
    uint16_t  searchCursor1;            /* +0x18: pair 1 cursor of SearchCandidate (printed by the dump) */
    uint16_t  searchLimit1;            /* +0x1A: pair 1 limit of SearchCandidate (printed by the dump) */
    uint8_t   searchWrapPending;            /* +0x1C: printed by the dump as a bool; SearchCandidate's wrap flag */
    uint8_t   hasTarget;            /* +0x1D: cleared by Init; printed by the dump as a bool */
    char      pad1E[0x20 - 0x1E];
    uint32_t  candidateCallback;           /* +0x20: a FUNCTION POINTER, not a vtable slot (0 = none). SearchCandidate calls it cdecl with
                                    (cx, cy, 0) and reads the int result. The simple and gather roles' type setters store it from
                                    the type record's table (the callback's name is not known). Keep the uint32_t type: other
                                    classes assign it. */
    char      pad24[0x4C - 0x24];
    Job       jobs[10];          /* +0x4C: the ten job counters */
    SoundSlot soundSlots[10];    /* +0x9C: the ten sound entries */
    uint8_t   level;             /* +0x164: the level of the role (the resource id of the level's graphics count) */
    uint8_t   levelLimit;        /* +0x165: the level's count of steps before the level advances */
    uint8_t   levelCounter;      /* +0x166: the steps of the level so far */
    uint8_t   cycle;             /* +0x167: the cycle of the extra sound */
    uint16_t  levelImageX;           /* +0x168: printed by the dump */
    uint16_t  levelImageY;           /* +0x16A: printed by the dump */
    uint8_t   levelFlags;        /* +0x16C: bit 0 = the level part runs, bit 0x40 = the second level is set up */
    uint8_t   nextLimit;         /* +0x16D: the level limit of the first level (copied at the advance) */
    char      pad16E[0x170 - 0x16E];
    uint32_t  extraSoundId;      /* +0x170: the sound of the cycle (0 = none) */
    uint8_t   extraChance;       /* +0x174: percent chance of the cycle's sound (100 = always) */
    uint8_t   extraTrigger;      /* +0x175: the cycle value that plays the sound */

    /* the steps that the roles' virtual slot 5 (StepAndDraw: the step of the role and the drawing of the building into the
       draw record) shares. Each role runs the ones it needs, in the original's order. */
    void RunBaseStep(game::simulation::CBuilding &building);        /* virtual slot 4 on the building */
    void StoreBuildingImage(game::simulation::CBuilding &building, game::simulation::DrawRecord &record, uint32_t job); /* the building
                                                                       image (0x586370, flags 1) with the job counters */
    void DrawBuilding(game::simulation::CBuilding &building, game::simulation::DrawRecord &record); /* both, the building's word +0x0C
                                                                       as the job */
    static void StorePlayerColour(game::simulation::DrawRecord &record, uint32_t player); /* the player's colour byte */
    void StoreLevelImage(game::simulation::DrawRecord &record) const;         /* levels[0] when the level is set (0x586770) */
    void StoreBaseImages(game::simulation::DrawRecord &record, uint32_t player); /* 0x429930 (thiscall, ret 8); the name is a guess */

    /* 0x42A160 (thiscall, one argument: the object; ret 4): the common first step of the buildings' slot 6. Clears the target and
       the flags of the role, clears its walk words (RoleClearFields), sets the object's flags (Bit25 on, UnderConstruction off), stores the
       object's id as the owner and in the cell word of its position, takes the footprint record (into +0x178, a member of each derived class), calls the object's
       virtual slot 6 with the footprint's hitpoints, then runs the worker 0x42A210 (not rebuilt, thiscall, no arguments). */
    uint32_t BaseInit(game::simulation::ObjectBase *object);

    /* 0x42A210 (thiscall, no arguments; ret 0; the eax it leaves is the result of BaseInit): the worker of the base init. It clears
       the ten sound slots (+0x9C) and loads them from the footprint's ten source entries (+0x1F8). See the .cpp */
    uint32_t LoadSoundSlots();

    /* 0x42A3C0 (thiscall, one argument: the kind; ret 4; no result): applies the kind record of the owner's race and the kind (the sound
       slots, the job counters, the level part). See the .cpp */
    void ApplyKind(int kind);
    void StoreTargetImage(game::simulation::DrawRecord::TargetImage &at);     /* when hasTarget is 1: the object image (0x4544B0) of
                                                                       the target object */

    /* the virtual slots that forward, or do nothing (their bodies are in IBuildingRole.cpp) */
    void NoOpSlot9();                                   /* slot 9 (0x41CEC0), no arguments */
    void NoOpSlot12();                                  /* slot 12 (0x41CED0), no arguments */
    bool ReturnFalse(int unused);                       /* slot 15 (0x41CEE0), one argument */
    void ForwardSlot14(int value);                      /* slot 16 (0x41CEF0): calls slot 14 with the value */
    void NoOpSlot18(int a, int b);                      /* slot 18 (0x41CF80), two arguments */
    bool ForwardSlot18(int a, int b);                   /* slot 19 (0x41CF90): calls slot 18 with (a, 0), returns true */
    void ForwardSlot20(int unused);                     /* slot 21 (0x41CF00): calls slot 20 with the targetId */
    void NoOpSlot29(int unused);                        /* slot 29 (0x42A680), one argument */
    void NoOpSlot31(int a, int b);                      /* slot 31 (0x41CF10), two arguments */

    /* The dispatch members: the building roles call these on a role. Each one goes through the vtable slot of the object
       (not a direct call: the subclasses override the slots). Named after the hook name of the slot (CallX, as IPileRole does);
       a slot that has no name in the vtables is CallSlotN. Same signatures as the call sites' function-pointer casts. */
    void CallScalarDeleting(unsigned flags) { ((void (CC_THISCALL *)(void *, unsigned))VFUNC(this, 2))(this, flags); }
    void CallStep(game::simulation::CBuilding *building) { ((void (CC_THISCALL *)(void *, game::simulation::CBuilding *))VFUNC(this, 3))(this, building); }
    void CallBaseStep(game::simulation::CBuilding *building) { ((void (CC_THISCALL *)(void *, game::simulation::CBuilding *))VFUNC(this, 4))(this, building); }
    void CallBaseSlot8() { ((void (CC_THISCALL *)(void *))VFUNC(this, 8))(this); }
    void CallNoOpSlot12() { ((void (CC_THISCALL *)(void *))VFUNC(this, 12))(this); }
    uint32_t CallSlot14(int32_t value) { return ((uint32_t (CC_THISCALL *)(void *, int32_t))VFUNC(this, 14))(this, value); }
    /* vtable slot 19 (ForwardSlot18, the rebuilt body at 0x41CF90; thiscall, two stack arguments (obj, id); ret 8; no result the
       callers read). Named Call<Name> because ForwardSlot18 is the base's body. */
    void CallForwardSlot18(void *obj, unsigned id) { ((void (CC_THISCALL *)(void *, void *, unsigned))VFUNC(this, 19))(this, obj, id); }
    void CallSlot18(void *obj, int flag) { ((void (CC_THISCALL *)(void *, void *, int))VFUNC(this, 18))(this, obj, flag); }
    void CallSlot18(int a, int b) { ((void (CC_THISCALL *)(void *, int, int))VFUNC(this, 18))(this, a, b); }
    void CallInit(int unused) { ((void (CC_THISCALL *)(void *, int))VFUNC(this, 20))(this, unused); }
    void CallSlot22(void *obj, int arg) { ((void (CC_THISCALL *)(void *, void *, int))VFUNC(this, 22))(this, obj, arg); }
    /* vtable slot 6 (Slot6 with the building; thiscall, one stack argument; ret 4). The base slot is a pure stub; the factory's
       roles give it a body (CMilitaryBuildingRole::Slot6). */
    void CallSlot6(game::simulation::CBuilding *building) { ((void (CC_THISCALL *)(void *, game::simulation::CBuilding *))VFUNC(this, 6))(this, building); }
    uint32_t CallKind() { return ((uint32_t (CC_THISCALL *)(void *))VFUNC(this, 28))(this); }
    void CallDepositGoods(game::simulation::CBuilding *building) { ((void (CC_THISCALL *)(void *, game::simulation::CBuilding *))VFUNC(this, 24))(this, building); }
    void CallReleaseTarget(void *obj) { ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 25))(this, obj); }
};

static_assert(offsetof(IBuildingRole, vtable) == 0x00, "vtable");
static_assert(offsetof(IBuildingRole, active) == 0x04, "active");
static_assert(offsetof(IBuildingRole, flag05) == 0x05, "flag05");
static_assert(offsetof(IBuildingRole, ownerId) == 0x06, "ownerId");
static_assert(offsetof(IBuildingRole, targetId) == 0x08, "targetId");
static_assert(offsetof(IBuildingRole, ticks) == 0x0A, "ticks");
static_assert(offsetof(IBuildingRole, candidateValue) == 0x0C, "candidateValue");
static_assert(offsetof(IBuildingRole, candidatePosition) == 0x10, "candidatePosition");
static_assert(offsetof(IBuildingRole, searchCursor0) == 0x14, "searchCursor0");
static_assert(offsetof(IBuildingRole, searchLimit0) == 0x16, "searchLimit0");
static_assert(offsetof(IBuildingRole, searchCursor1) == 0x18, "searchCursor1");
static_assert(offsetof(IBuildingRole, searchLimit1) == 0x1A, "searchLimit1");
static_assert(offsetof(IBuildingRole, searchWrapPending) == 0x1C, "searchWrapPending");
static_assert(offsetof(IBuildingRole, hasTarget) == 0x1D, "hasTarget");
static_assert(offsetof(IBuildingRole, candidateCallback) == 0x20, "candidateCallback");
static_assert(offsetof(IBuildingRole::SoundSlot, job) == 0x04, "job");
static_assert(offsetof(IBuildingRole, jobs) == 0x4C, "jobs");
static_assert(offsetof(IBuildingRole, soundSlots) == 0x9C, "soundSlots");
static_assert(offsetof(IBuildingRole, level) == 0x164, "level");
static_assert(offsetof(IBuildingRole, cycle) == 0x167, "cycle");
static_assert(offsetof(IBuildingRole, levelImageX) == 0x168, "levelImageX");
static_assert(offsetof(IBuildingRole, levelImageY) == 0x16A, "levelImageY");
static_assert(offsetof(IBuildingRole, levelFlags) == 0x16C, "levelFlags");
static_assert(offsetof(IBuildingRole, nextLimit) == 0x16D, "nextLimit");
static_assert(offsetof(IBuildingRole, extraSoundId) == 0x170, "extraSoundId");
static_assert(offsetof(IBuildingRole, extraChance) == 0x174, "extraChance");
static_assert(offsetof(IBuildingRole, extraTrigger) == 0x175, "extraTrigger");
static_assert(sizeof(IBuildingRole::SoundSlot) == 0x14, "SoundSlot is 0x14 bytes");
static_assert(sizeof(IBuildingRole::Job) == 0x08, "Job is 8 bytes");

}
}

/* the hook entries (thiscall; the argument lists as the original's stack cleanup) */
game::roles::IBuildingRole *CC_THISCALL S4R_IBuildingRole_ScalarDeleting(game::roles::IBuildingRole *self, unsigned flags);
void CC_THISCALL S4R_IBuildingRole_SetVtableOnly(game::roles::IBuildingRole *self);
void CC_THISCALL S4R_IBuildingRole_Dump(game::roles::IBuildingRole *self, void *stream);
game::roles::IBuildingRole *CC_THISCALL S4R_IBuildingRole_LoadFromStream(game::roles::IBuildingRole *self, void *stream); /* 0x428D70 (ret 4) */
void CC_THISCALL S4R_IBuildingRole_BaseStep(game::roles::IBuildingRole *self, game::simulation::CBuilding *building);
uint32_t CC_THISCALL S4R_IBuildingRole_BaseInit(game::roles::IBuildingRole *self, game::simulation::ObjectBase *object); /* 0x42A160 (ret 4) */
void CC_THISCALL S4R_IBuildingRole_Init(game::roles::IBuildingRole *self, int unused);
int CC_THISCALL S4R_IBuildingRole_ScaledCount(game::roles::IBuildingRole *self, int n);
void CC_THISCALL S4R_IBuildingRole_NoOpSlot9(game::roles::IBuildingRole *self);
void CC_THISCALL S4R_IBuildingRole_NoOpSlot12(game::roles::IBuildingRole *self);
uint8_t CC_THISCALL S4R_IBuildingRole_ReturnFalse(game::roles::IBuildingRole *self, int unused);
void CC_THISCALL S4R_IBuildingRole_ForwardSlot14(game::roles::IBuildingRole *self, int value);
void CC_THISCALL S4R_IBuildingRole_NoOpSlot18(game::roles::IBuildingRole *self, int a, int b);
uint8_t CC_THISCALL S4R_IBuildingRole_ForwardSlot18(game::roles::IBuildingRole *self, int a, int b);
void CC_THISCALL S4R_IBuildingRole_ForwardSlot20(game::roles::IBuildingRole *self, int unused);
void CC_THISCALL S4R_IBuildingRole_NoOpSlot29(game::roles::IBuildingRole *self, int unused);
void CC_THISCALL S4R_IBuildingRole_NoOpSlot31(game::roles::IBuildingRole *self, int a, int b);
uint8_t CC_THISCALL S4R_IBuildingRole_AcquireTarget(game::roles::IBuildingRole *self, game::simulation::CBuilding *building); /* 0x429520 */
void CC_THISCALL S4R_IBuildingRole_ReleaseTarget(game::roles::IBuildingRole *self, game::simulation::ObjectBase *obj); /* 0x429670 */
void CC_THISCALL S4R_IBuildingRole_DepositGoods(game::roles::IBuildingRole *self, game::simulation::CBuilding *building); /* 0x429800 */
void CC_THISCALL S4R_IBuildingRole_BaseSlot8(game::roles::IBuildingRole *self); /* 0x4295A0 (thiscall, ret 0) */
void CC_THISCALL S4R_IBuildingRole_StoreBaseImages(game::roles::IBuildingRole *self, game::simulation::DrawRecord *record, uint32_t player); /* 0x429930 (thiscall, ret 8) */
uint8_t CC_THISCALL S4R_IBuildingRole_SearchCandidate(game::roles::IBuildingRole *self, game::simulation::CBuilding *building, int n); /* 0x429A50 (thiscall, ret 8) */

uint32_t CC_THISCALL S4R_IBuildingRole_LoadSoundSlots(game::roles::IBuildingRole *self); /* 0x42A210 (ret 0) */
void CC_THISCALL S4R_IBuildingRole_ApplyKind(game::roles::IBuildingRole *self, int kind); /* 0x42A3C0 (ret 4) */

#endif

/* game/roles/ISettlerRole.hpp - the settler role interface (RTTI ISettlerRole, vtable 0x5C67A8) and the part of it the
   rebuilt roles use: the target of a goal (0x458FE0), the word at +0x22 (0x444AA0) and the goal check (0x459750).
   The role object: the vtable at +0x00, the target position at +0x18 (x low word, y high word), the position the
   settler had before at +0x1C, the target object's id at +0x20, the current task's object id at +0x22 and a byte at +0x2C. See s4.h. */
#ifndef S4R_ISETTLERROLE_HPP
#define S4R_ISETTLERROLE_HPP

#include "game/objects/SelectionMark.hpp"
#include "game/roles/CWarriorBehavior.hpp"
#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/tasks/CEntityTask.hpp"
#include "game/objects/MovingEntity.hpp"
#include "WrapperTrace.hpp"

/* ISettlerRole.cpp */

namespace game {
namespace roles {

/* ISettlerRole.cpp: the float token of the text fields (the walk target and step of the house worker): the spaces are skipped, then
   the characters up to the next space are read and converted with atof. */
float ReadFloatToken(io::stream::TextReader &stream);

class ISettlerRole {
public:
    /* tag of the constructors that build a new role (the original's constructors). The default constructor writes only
       the vtable pointer: the stream loaders fill the fields afterwards. */
    struct Created {};

    ISettlerRole() {}
    explicit ISettlerRole(Created) { Construct(); }

    /* The virtual table (0x5C67A8 in the original), in the original's slot order. The "Virtual" names keep them apart from
       the role classes' members of the same work, which the hook entries call directly. */
    virtual int VirtualTypeId() = 0;                                                        /* 0 */
    virtual void VirtualDump(io::stream::TextWriter &stream) { DumpBase(this, stream); }            /* 1 */
    virtual ~ISettlerRole() {}                                                              /* 2 */
    virtual void VirtualReregisterWalk(game::simulation::ObjectBase *settler) = 0;          /* 3 */
    virtual void VirtualBaseStep(game::simulation::ObjectBase *settler) { BaseStep(settler); } /* 4 */
    virtual void *VirtualMakeWalker(game::simulation::ObjectBase *settler) = 0;             /* 5 */
    virtual void VirtualStepTarget(game::simulation::ObjectBase *settler) { StepTarget(settler); } /* 6 */
    virtual void VirtualJobStep(game::simulation::ObjectBase *settler) = 0;                 /* 7 */
    virtual void VirtualWalkAdvance(game::simulation::ObjectBase *) {}                      /* 8 */
    virtual void VirtualReleaseStep(game::simulation::ObjectBase *settler) = 0;             /* 9 */
    virtual void VirtualLogicStep(game::simulation::ObjectBase *settler) = 0;               /* 10 */
    virtual void VirtualAssign(game::simulation::ObjectBase *settler) = 0;                  /* 11 */
    virtual void VirtualSetWord20(uint32_t word) { SetTargetWord(word); }                   /* 12 */
    virtual void VirtualSetTask(uint16_t value) { SetTask(value); }                         /* 13 */
    virtual void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) = 0; /* 14 */
    virtual uint8_t VirtualStepSector(game::simulation::ObjectBase *settler) { return StepSectorOfSettler(settler); } /* 15 */
    virtual uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) { return ReleaseBase(settler, value); } /* 16 */
    virtual int VirtualAdjustValue(int value) { return BaseReturnArg(value); }              /* 17 */
    virtual int VirtualRoleId() = 0;                                                        /* 18 */
    virtual uint32_t VirtualIsIdle() { return 0; }                                          /* 19 */
    virtual void VirtualSetByKind(int kind, int value)                                      /* 20 */
    {
        if (kind == 0)
            targetId = static_cast<uint16_t>(value);
        else if (kind == 2)
            linkedObjectId = static_cast<uint16_t>(value);
    }
    virtual uint32_t VirtualGetByKind(int kind)                                             /* 21 */
    {
        if (kind == 0)
            return targetId;
        if (kind == 2)
            return linkedObjectId;
        return 0;
    }
    virtual CWarriorBehavior *VirtualBehavior() { return nullptr; }                         /* 22 */
    virtual uint32_t VirtualFlags() { return BaseReturnZero23(); }                          /* 23 */
    virtual uint32_t VirtualSetFlags(uint32_t value) { return BaseReturnZero24(static_cast<int>(value)); } /* 24 */
    virtual uint32_t VirtualAddFlags(uint32_t bits) { return BaseReturnZero25(static_cast<int>(bits)); }   /* 25 */
    virtual uint32_t VirtualClearFlags(uint32_t bits) { return BaseReturnZero26(static_cast<int>(bits)); } /* 26 */
    virtual int VirtualSelectionMark(game::simulation::ObjectBase *settler)                 /* 27 */
    {
        return static_cast<int>(BaseSelectionMark(static_cast<int>(reinterpret_cast<uintptr_t>(settler))));
    }
    virtual int VirtualReturnZero28() { return BaseReturnZero(); }                          /* 28 */
    virtual uint8_t VirtualReturnFalse29(int value) { return BaseReturnFalse(value) ? 1 : 0; } /* 29 */
    virtual uint8_t VirtualFindCellNear(const game::simulation::ObjectBase *from, int index) /* 30 */
    {
        return FindCellNear(from, index) ? 1 : 0;
    }
    virtual uint8_t VirtualCheckGoal(game::simulation::ObjectBase *settler) { return CheckGoal(settler) ? 1 : 0; } /* 31 */
    virtual void VirtualStartWalkTasks(game::simulation::ObjectBase *settler, game::tasks::EntityTaskList *walk,
                                       unsigned wordA, unsigned wordB, unsigned flags)      /* 32 */
    {
        StartWalkTasks(settler, walk, wordA, wordB, flags);
    }

    /* 0x458C10 (the body of slot 6): the step after a move, and 0x4597F0 (the body of slot 15): the eco sector's step of
       the settler's cell. Both are in CShamanRole.cpp. */
    void StepTarget(game::simulation::ObjectBase *settler);
    uint8_t StepSectorOfSettler(game::simulation::ObjectBase *settler);

    /* 0x4586C0 (thiscall, no arguments; ret 0): the start values of the base fields; the constructors of the roles run
       it first. */
    void Construct();

    /* 0x458710 (thiscall, one argument: the stream; ret 4): the base load of a settler role; returns the role (see
       ISettlerRole.cpp for the fields and the version check) */
    ISettlerRole &Load(io::stream::TextReader &stream);

    /* 0x458FE0 (thiscall, two arguments: the settler, the value; ret 0xC; a third argument is pushed but unused):
       the role remembers the settler's position (+0x1C) and takes the value as its target position (+0x18) */
    void SetTarget(game::simulation::ObjectBase *settler, int value);

    /* 0x459020 (thiscall, two arguments: the settler, the cursor record (the settler's queue node + 8); ret 8): the base
       pre-step of the logic. Copies the record's fields into the role and the settler (see ISettlerRole.cpp). */
    void SetCursor(game::simulation::ObjectBase *settler, const game::tasks::CEntityTask &record);

    /* 0x459000 (thiscall, four arguments: the settler, x, y and a flag the original never reads; ret 0x10): the target
       position from two values, the same as SetTarget with the value (y << 16) + x */
    void SetTargetPos(game::simulation::ObjectBase *settler, int x, int y);

    /* The settler of a role call as the moving entity it is. The roles get it as an ObjectBase or an untyped pointer; it
       is a CSettler, so a MovingEntity (RTTI: CSettler derives from IMovingEntity). The role keeps no settler itself. */
    static game::simulation::MovingEntity &MovingOf(void *settler)
    {
        return *static_cast<game::simulation::MovingEntity *>(settler);
    }

    /* 0x479FD0 as the roles call it: the settler's walker goes to pos with flags (MovingEntity::WalkTo) */
    static void WalkSettler(game::simulation::ObjectBase *settler, int pos, int flags);

    /* 0x444AA0 (thiscall, one argument; ret 4): sets taskObjectId (+0x22) */
    void SetTask(uint16_t value);

    /* 0x4504B0 (thiscall, no arguments; ret 0): the position (+0x18) of the object whose id is taskObjectId (+0x22; the
       CObjectList at that id); 0 when the id is 0 or there is no object for it */
    game::map::MapPosition TaskObjectPos() const;

    /* 0x459750 (thiscall, one argument: the settler; ret 4): true when the role has a target object (+0x20 non-zero);
       otherwise the release of the settler through the role's virtual slot 16 (the -1 event) and false */
    bool CheckGoal(game::simulation::ObjectBase *settler);

    /* 0x459630 (thiscall, two arguments: an object whose position (+0x18) is the start, and an index into the ring table; ret 8):
       the ring search. The index selects a range [low, high] of the neighbour offsets (the words at 0x66E5B8 and 0x66E5BE, 4 bytes
       a step); the offsets are tried from high down to low (the pairs of signed bytes at 0x66E6EC / 0x66E6ED, 4 bytes a step). A
       neighbour cell inside the map (both coordinates below the width at 0x6829A8), in the start cell's sector (the high word of the
       sector record) and with no bit 0x77 in its flag byte (0x681CF0 + cell) is taken: its position (y high word, x low word) is
       stored at +0x1C (prevPos) and true is returned. Otherwise false, and +0x1C is not written. The name is a guess from the use. */
    bool FindCellNear(const game::simulation::ObjectBase *from, int index);

    /* 0x452F40 (thiscall, the settler; ret 4): the walk check of the settler roles (CPioneerRole, CPriestRole, CThiefRole).
       False at once when the byte at the settler's queue node + 0x0C is not 7; otherwise true, after the walk (see
       ISettlerRole.cpp) */
    bool WalkCheck(game::simulation::ObjectBase *settler);

    /* 0x4530C0 (stdcall, one argument: the settler; ret 4; ecx not read; eax = the settler at the ret): the settler's flags get
       0x30000 and lose bit 28 (0x10000000). The name is a guess from the use (the area watch of the saboteur and the thief). */
    static game::simulation::ObjectBase *SetAreaWatchFlags(game::simulation::ObjectBase *settler);
    /* 0x4530E0 (stdcall, one argument: the settler; ret 4; ecx not read; eax = the settler at the ret): the reverse of
       SetAreaWatchFlags: 0x30000 is cleared and bit 28 (0x10000000) is set. */
    static game::simulation::ObjectBase *ClearAreaWatchFlags(game::simulation::ObjectBase *settler);

    /* 0x452FF0 (thiscall, one argument: the settler; ret 4): the area watch of the settler roles (the saboteur's and the thief's
       field64 interval). The settler's tile cell (its tile record's owner, the team table 0x8076DC) decides whether the enemy
       check runs: with bit 28 clear, when the owner's team is the settler's team or none, an enemy within 15 cells (the
       area check 0x51CDB0, flag 0x3C) clears the watch state (0x4530E0, by address); with bit 28 set, an enemy within 6 cells
       sets it (SetAreaWatchFlags). Returns 15 when bit 28 is set afterwards, otherwise 45. The name is a guess. */
    int32_t WatchAreaInterval(game::simulation::ObjectBase *settler);

    /* the record of the walk table at 0x732F80 (8 bytes each): the dword at +0 (the sound id), the byte at +4 (the chance
       of the step, 100 = always) and the byte at +5 (the settler's walk byte +0x24 must match it) */
    struct WalkRecord {
        int32_t value;
        uint8_t kind;
        uint8_t flag;
    };

    /* 0x474310 (cdecl, two arguments: the index, the output record; ret 0): copies the walk record at the index (the
       settler's word +0x26). Only called by WalkStep. */
    static void LookupWalkRecord(unsigned index, WalkRecord *out);

    /* 0x732F80: the walk table, 8-byte WalkRecord entries (read by LookupWalkRecord) */
    static WalkRecord *WalkTable() { alignas(4) static uint8_t storage[0xB78]; return reinterpret_cast<WalkRecord *>(storage); }

    /* 0x458CE0 (thiscall, the settler; ret 4): the base step of the walk of the settler roles. Sets the role's word +8 to
       the ticks since the settler's last step (the settler's dword at +0x2C), then the state switch (see ISettlerRole.cpp).
       CHouseWorkerRole::TickStep calls it. */
    void WalkStep(game::simulation::ObjectBase *settler);
    /* 0x459790 (thiscall, three arguments: the settler, the kind, the flag; ret 0xC): the release of one kind: the role's
       slot 21 gives the object id of the kind (0 = none, 0xFFFF = no object); the object gets its release (slot 16, or
       0x41A8C0 when the flag is set), then the role's slot 20 runs with (kind, 0) */
    void ReleaseKind(game::simulation::ObjectBase *settler, int kind, int flag);

    /* 0x459470 (thiscall, two arguments: the settler, the value; ret 8): the base release of the role. The value is never
       read. Returns 1 when the settler was turned into a flee role (0x453AF0), else 0 (after 0x454010). */
    uint8_t ReleaseBase(game::simulation::ObjectBase *settler, int value);

    /* 0x459260 (thiscall, five stack arguments: the settler, the walk list, two words, the flags; ret 0x14; void): puts
       two walk tasks (types 7 and 0x11) in front of the list's head, sets the settler's walk chain (+0x58) to the list and
       +0x48 to 0xFFFF; with a list of exactly two tasks the cursor (+0x5C) is the first one and the role's slot 10 runs.
       The EH frame of the original is not reproduced (see ISettlerRole.cpp). */
    __attribute__((noinline)) void StartWalkTasks(game::simulation::ObjectBase *settler, game::tasks::EntityTaskList *walk,
                                                  unsigned wordA, unsigned wordB, unsigned flags);

    /* calls of the virtual slots under the names the callers use */

    /* virtual slot 3 (thiscall, one argument: the settler; ret 4): registers the settler's walk again (0x526010; the carrier's
       ReregisterWalker 0x445440, the house worker's UnregisterWalk 0x44F010). The stream constructor of the settler calls it. */
    void CallReregisterWalk(game::simulation::ObjectBase *settler)
    {
        VirtualReregisterWalk(settler);
    }

    /* virtual slot 9: the step after a release (ROLE_VT_RELEASE_STEP). Carrier: QueueStep 0x445DC0; House worker
       0x44F6F0; hunter 0x450280; pioneer 0x451600; ISettlerRole itself has the pure stub 0x5B037A */
    void ReleaseStep(game::simulation::ObjectBase *settler)
    {
        VirtualReleaseStep(settler);
    }

    /* virtual slot 10: the logic step. Carrier 0x445880; house worker 0x44F3D0; hunter 0x450000; pioneer 0x4513E0 */
    void LogicStep(game::simulation::ObjectBase *settler)
    {
        VirtualLogicStep(settler);
    }

    /* virtual slot 16: the release, two arguments (the settler, the value; ROLE_VT_RELEASE). Base release 0x459470;
       carrier 0x445E80 (Release16); hunter 0x450460 */
    void ReleaseVirtual(game::simulation::ObjectBase *settler, int value)
    {
        VirtualRelease(settler, value);
    }

    /* virtual slot 4 (BaseStepBody, the base step 0x458F20; thiscall, one argument: the settler; ret 4). The body is
       rebuilt as BaseStep; the wrapper keeps the slot's name. */
    void CallBaseStepBody(game::simulation::ObjectBase *settler)
    {
        S4R_COUNT_WRAPPER(ISettlerRole_BaseStepBody);
        if (S4R_WRAPPER_VIRTUAL(ISettlerRole_BaseStepBody))
            VirtualBaseStep(settler);
        else
            BaseStep(settler);
    }

    /* virtual slot 20 (SetByKind, ISelectableSettlerRole::SetByKind 0x459410; thiscall, two arguments: the kind, the value;
       ret 8). Named Call<Name> because the selectable roles have a rebuilt body of that name. */
    void CallSetByKind(int kind, int value)
    {
        VirtualSetByKind(kind, value);
    }

    /* virtual slot 21 (GetByKind, ISelectableSettlerRole::GetByKind 0x459440; thiscall, one argument: the kind; ret 4;
       returns the word zero-extended, the callers use all of eax). */
    uint32_t CallGetByKind(int kind)
    {
        return VirtualGetByKind(kind);
    }

    /* vtable slot 12 (SetWord20, ISelectableSettlerRole::SetWord20 0x444A90; thiscall, one argument: the word; ret 4). Every
       role class has the same body in this slot (vtcmp: DIRECT), so the word goes straight to targetId. The vtable route is
       kept for S4REBUILD_SKIP of the wrapper. */
    void CallSetWord20(uint32_t word)
    {
        S4R_COUNT_WRAPPER(ISettlerRole_SetWord20);
        if (S4R_WRAPPER_VIRTUAL(ISettlerRole_SetWord20))
            VirtualSetWord20(word);
        else
            SetTargetWord(word);
    }

    /* the body of slot 12 (0x444A90): the word at +0x20 (targetId) gets the low 16 bits of the argument. Called directly. */
    __attribute__((noinline)) void SetTargetWord(uint32_t word)
    {
        targetId = static_cast<uint16_t>(word);
    }

    /* vtable slot 32 (StartWalkTasks, ISettlerRole::StartWalkTasks 0x459260; thiscall, five stack arguments: the settler, the
       walk list, two words, the flags; ret 0x14; void). Every role class has the same body in this slot (vtcmp: DIRECT). */
    void CallStartWalkTasks(game::simulation::ObjectBase *settler, game::tasks::EntityTaskList *walk,
                            unsigned wordA, unsigned wordB, unsigned flags)
    {
        S4R_COUNT_WRAPPER(ISettlerRole_StartWalkTasks);
        if (S4R_WRAPPER_VIRTUAL(ISettlerRole_StartWalkTasks))
            VirtualStartWalkTasks(settler, walk, wordA, wordB, flags);
        else
            StartWalkTasks(settler, walk, wordA, wordB, flags);
    }

    /* vtable slot 2 (the scalar deleting destructor; thiscall, one stack argument (the flags); ret 4). Bit 0 of the flags
       frees the role. Named Call<Name> because ScalarDeleting is the base's rebuilt body. */
    void CallScalarDeleting(unsigned flags)
    {
        if ((flags & 1) != 0)
            delete this;
        else
            this->~ISettlerRole();
    }

    /* vtable slot 5 (MakeWalker; thiscall, one stack argument (the settler); ret 4; returns the walker object or null).
       The carrier, donkey, hunter, pioneer, free worker and house worker roles all name it MakeWalker. */
    void *CallMakeWalker(game::simulation::ObjectBase *settler)
    {
        return VirtualMakeWalker(settler);
    }

    /* vtable slot 11 (Assign; thiscall, one stack argument (the settler); ret 4): the role gets the settler as its event.
       Named Assign in the carrier and donkey roles; the other roles name it Begin, PrepareWalk, ClearWalk or BeginWalk. */
    void CallAssign(game::simulation::ObjectBase *settler)
    {
        VirtualAssign(settler);
    }

    /* vtable slot 14 (HandleEvent; thiscall, two stack arguments (the settler, the event value); ret 8; returns eax).
       The squad leader role names it ConvertEventIntoGoal. A call of the table slot and not of the C++ virtual: the
       bodies are void and the caller passes the eax they leave on. */
    uint32_t CallHandleEvent(game::simulation::ObjectBase *settler, int value)
    {
        return ((uint32_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int))VFUNC(this, 14))(this, settler, value);
    }

    /* vtable slot 18 (RoleId; thiscall, no arguments; ret 0; returns the role's kind word in eax). Named RoleId in the carrier,
       donkey, flee and free worker roles; the callers compare the result with the settler's kinds. */
    uint32_t CallRoleId()
    {
        return static_cast<uint32_t>(VirtualRoleId());
    }

    /* +0x00: the vtable pointer */
    int8_t   state;      /* +0x04: the role's state (the switch of the logic step, CPioneerRole::LogicUpdate) */
    int8_t   goalFlags;  /* +0x05: the answer of the goal check 0x454550 (BaseStep), or StartSettlerStep's value; bits 8,
                             0x20 and 0x40 are tested */
    int8_t   duration; /* +0x06: the task's duration (CEntityTask; the argument of the job step) */
    int8_t   frames; /* +0x07: the task's frame count */
    uint16_t elapsedTicks; /* +0x08: the ticks since the settler's last step (WalkStep); the frame advances by this */
    uint8_t  forward; /* +0x0A: the task's forward flag (non-zero: the frames count up from 0); the constructor sets 1 */
    uint8_t  entity; /* +0x0B: the task's entity byte, when not 0 (the house worker's work place mark) */
    uint8_t  queueSkipCount; /* +0x0C: the number of queue entries ResetQueue skips (gardener, dark gardener, thief) */
    char     padD;      /* +0x0D: zeroed by the constructor, not read */
    int16_t  stepX; /* +0x0E: the task's x, a signed step */
    int16_t  stepY; /* +0x10: the task's y, a signed step */
    uint16_t settlerId;  /* +0x12: the id of the settler that has the role (the Assign functions store settler->id) */
    /* +0x14: the id of the object the carrier and thief roles step to (CObjectList index; the carrier and the thief read it as a
       pile: slot 15 answer, QueueStep with the settler id). The selectable roles store it for kind 2. The name is a guess. */
    uint16_t linkedObjectId;
    game::map::MapPosition targetPos; /* +0x18: the target position (game/MapPosition.hpp: x low word, y high word) */
    int      prevPos;    /* +0x1C: the settler's position when the target was set */
    uint16_t targetId;    /* +0x20: the id of the target object (0 = none; CheckGoal releases the settler then) */
    uint16_t taskObjectId; /* +0x22: the id of the object of the current task (SetTask; the queue record's word +0x10) */
    float    walkX;     /* +0x24: the house worker's walk target, x (CHouseWorkerRole) */
    float    walkY;     /* +0x28: the house worker's walk target, y (CHouseWorkerRole) */
    union {
        uint8_t byte2C; /* +0x2C: the mark passed to the cell release (0x41B6F0) when non-zero */
        float   walkStepX; /* +0x2C: the house worker's walk step, x (CHouseWorkerRole); the same bytes as byte2C */
        int32_t  dword2C;  /* +0x2C: the same four bytes as a dword (slave, mushroom farmer) */
        uint16_t word2C;   /* +0x2C: the same as a word (the digger's cell word, the flag word of the selectable roles) */
        struct {
            uint8_t pad2C;
            uint8_t byte2D; /* +0x2D: a flag byte of the builder, carrier, free worker and tower soldier */
            uint8_t byte2E; /* +0x2E: the digger's, donkey's and tower soldier's byte */
            uint8_t byte2F; /* +0x2F: the donkey's and tower soldier's byte */
        };
        struct {
            uint16_t pad2Cw;
            uint16_t word2E; /* +0x2E: the carrier's and free worker's word */
        };
    };

public:
    /* 0x459890 (thiscall, one argument; ret 4): virtual slot 27 of the settler base, returns the plain settler mark (the argument is not used) */
    game::simulation::SelectionMark BaseSelectionMark(int unused);

    /* 0x459870 (thiscall, no arguments; ret 0): virtual slot 28, returns 0 */
    int BaseReturnZero();

    /* 0x459860 (thiscall, one argument; ret 4): virtual slot 29, returns false (the argument is not used) */
    bool BaseReturnFalse(int unused);

    /* 0x444AE0 (thiscall, no arguments; ret 0): virtual slot 23, returns 0 */
    uint32_t BaseReturnZero23();

    /* 0x444AF0 (thiscall, one argument; ret 4): virtual slot 24, returns 0 (the argument is not used) */
    uint32_t BaseReturnZero24(int unused);

    /* 0x444B00 (thiscall, one argument; ret 4): virtual slot 25, returns 0 (the argument is not used) */
    uint32_t BaseReturnZero25(int unused);

    /* 0x444B10 (thiscall, one argument; ret 4): virtual slot 26, returns 0 (the argument is not used) */
    uint32_t BaseReturnZero26(int unused);

    /* 0x444AB0 (thiscall, one argument; ret 4): virtual slot 17, returns its argument */
    int BaseReturnArg(int value);

    /* 0x444B70 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor. Stores the vtable
       0x5C67A8 back and frees the object (0x5AFEF6) when bit 0 of the flags is set. Returns the object. */
    ISettlerRole *ScalarDeleting(unsigned flags);

    /* 0x458F20 (thiscall, one argument: the settler; ret 4): the body of virtual slot 4 (BaseStep dispatches to it). Asks the
       settler's goal check 0x454550 (original, a MovingEntity function: the boundary), stores the answer at +0x05 and acts on
       its bits: 0x20 runs slot 9, 0x40 slot 16 with -1; a low nibble of 6 or more registers the settler (1); otherwise the
       settler's step byte +0x45 is set to 0xFF and the duration (+0x06) is 9, or 8 / 7 by the cell flag for the walk jobs 1
       and 0x3C, and the settler is registered with it. */
    __attribute__((noinline)) void BaseStep(game::simulation::ObjectBase *settler);

    /* 0x459880 (static: the settler is the one stack argument, ecx is not read; ret 4): the settler's goal check 0x454550
       (thiscall on the settler, no arguments, ret 0; a MovingEntity function, not rebuilt). Returns its eax in full; the
       callers read the low byte (CFleeRole). */
    static uint32_t SettlerGoalCheck(game::simulation::ObjectBase *settler);

    /* 0x45CC70 (thiscall, two arguments: the settler, the value; ret 8): the role's byte +5 gets the value. When the low nibble
       of the value is below 6, the role's duration (+6) becomes 9, or 7 when the settler's flags have the low nibble 2; the
       settler's logic update is registered with the duration (0x470C70, the settler's RegisterForLogicUpdate) and its step
       remaining (+0x45 of the moving entity) becomes 0xFF. Otherwise the registration is with 1. Then the settler's action
       (+0x46) is 0 when the value has bit 0x10, else 5. The name is a guess. */
    void StartSettlerStep(game::simulation::ObjectBase *settler, uint32_t value);

    /* 0x444B60, 0x447620 and 0x448100 (thiscall, no arguments; ret 0): the base-part store of the interface. Each stores the
       vptr 0x5C67A8 at +0x00 and nothing else; the destructor bodies of the derived roles (CBuilderRole, CDiggerRole,
       CDonkeyRole) call them. */
    void SetVtableOnly();

    /* 0x458920 (thiscall, one argument: the stream; ret 4; returns eax, the stream): slot 1 of ISettlerRole, the debug dump of
       the base fields, also run first by the derived roles' dumps. Static with the role as void * so that the callers pass their
       this unchanged. */
    static io::stream::TextWriter &DumpBase(void *self, io::stream::TextWriter &stream);
};

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(ISettlerRole, byte2C) == 0x2C, "byte2C");
static_assert(offsetof(ISettlerRole, byte2D) == 0x2D, "byte2D");
static_assert(offsetof(ISettlerRole, byte2E) == 0x2E, "byte2E");
static_assert(offsetof(ISettlerRole, byte2F) == 0x2F, "byte2F");
static_assert(offsetof(ISettlerRole, word2E) == 0x2E, "word2E");
static_assert(offsetof(ISettlerRole, state) == 0x04, "state");
static_assert(offsetof(ISettlerRole, duration) == 0x06, "duration");
static_assert(offsetof(ISettlerRole, stepX) == 0x0E, "stepX");
static_assert(offsetof(ISettlerRole, stepY) == 0x10, "stepY");
static_assert(offsetof(ISettlerRole, targetPos) == 0x18, "targetPos");
static_assert(offsetof(ISettlerRole, prevPos) == 0x1C, "prevPos");
static_assert(offsetof(ISettlerRole, targetId) == 0x20, "targetId");
static_assert(offsetof(ISettlerRole, taskObjectId) == 0x22, "taskObjectId");
static_assert(offsetof(ISettlerRole, byte2C) == 0x2C, "byte2C");
static_assert(offsetof(ISettlerRole, settlerId) == 0x12, "settlerId");
static_assert(offsetof(ISettlerRole, linkedObjectId) == 0x14, "linkedObjectId");
static_assert(offsetof(ISettlerRole, walkX) == 0x24, "walkX");
static_assert(offsetof(ISettlerRole, walkY) == 0x28, "walkY");
static_assert(offsetof(ISettlerRole, walkStepX) == 0x2C, "walkStepX");
#pragma clang diagnostic pop
static_assert(sizeof(ISettlerRole) == 0x30, "the derived roles start at 0x30");
static_assert(sizeof(ISettlerRole::WalkRecord) == 8, "the walk table has 8-byte records");
static_assert(offsetof(ISettlerRole::WalkRecord, kind) == 4, "kind");
static_assert(offsetof(ISettlerRole::WalkRecord, flag) == 5, "flag");

/* throw info 0x60C650: the settler load's error (a bad version): throws the game's invalid-map exception
   (ISettlerRole.cpp). Shared with the thief loader (CThiefRole::Load). Does not return. */
void ThrowSettlerLoadError();

/* a 16-bit field of a settler stream, stored as its low byte (0x5C151C, the original's short read). ISettlerRole.cpp. */
uint8_t ReadByteField(io::stream::TextReader &stream);

/* one entry of a loaded entity list: the persistence registry reads an object of the stream (0x4088D0, cdecl) and the RTTI
   cast to CEntityTask (0x5B03B0) gives its CEntityTask (the type descriptors 0x626890 and 0x626D38). */
game::tasks::CEntityTask *ReadEntityObject(io::stream::TextReader &stream);


}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_ISettlerRole_Construct(game::roles::ISettlerRole *self);
void *CC_THISCALL S4R_ISettlerRole_Load(game::roles::ISettlerRole *self, void *stream);
void CC_THISCALL S4R_ISettlerRole_SetTargetPos(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, int x, int y, int unused);
void CC_THISCALL S4R_ISettlerRole_SetCursor(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, const game::tasks::CEntityTask *record);
void CC_THISCALL S4R_ISettlerRole_SetTarget(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, int value, int unused);
game::simulation::ObjectBase *CC_STDCALL S4R_ISettlerRole_SetAreaWatchFlags(game::simulation::ObjectBase *settler); /* 0x4530C0 (ret 4) */
game::simulation::ObjectBase *CC_STDCALL S4R_ISettlerRole_ClearAreaWatchFlags(game::simulation::ObjectBase *settler); /* 0x4530E0 (ret 4) */
int32_t CC_THISCALL S4R_ISettlerRole_WatchAreaInterval(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler); /* 0x452FF0 (ret 4) */
void CC_THISCALL S4R_ISettlerRole_SetTaskObject(game::roles::ISettlerRole *self, int value);
int CC_THISCALL S4R_ISettlerRole_TaskObjectPos(game::roles::ISettlerRole *self);
void CC_THISCALL S4R_ISettlerRole_SetVtableOnly(game::roles::ISettlerRole *self); /* 0x444B60, 0x447620, 0x448100 */
io::stream::TextWriter *CC_THISCALL S4R_ISettlerRole_DumpBase(void *self, io::stream::TextWriter *stream); /* 0x458920: slot 1, the debug dump */
uint8_t CC_THISCALL S4R_ISettlerRole_FindCellNear(game::roles::ISettlerRole *self, const game::simulation::ObjectBase *from, int index);
uint8_t CC_THISCALL S4R_ISettlerRole_CheckGoal(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler);
uint8_t CC_THISCALL S4R_ISettlerRole_WalkCheck(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_ISettlerRole_ReleaseKind(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, int kind, int flag);
uint8_t CC_THISCALL S4R_ISettlerRole_ReleaseBase(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, int value);
void CC_THISCALL S4R_ISettlerRole_StartWalkTasks(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler,
                                                 game::tasks::EntityTaskList *walk, unsigned wordA, unsigned wordB, unsigned flags);
void CC_THISCALL S4R_ISettlerRole_WalkStep(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler);
void CC_CDECL S4R_ISettlerRole_LookupWalkRecord(unsigned index, game::roles::ISettlerRole::WalkRecord *out);
int CC_THISCALL S4R_ISettlerRole_BaseSelectionMark(game::roles::ISettlerRole *self, int unused);
int CC_THISCALL S4R_ISettlerRole_BaseReturnZero(game::roles::ISettlerRole *self);
uint8_t CC_THISCALL S4R_ISettlerRole_BaseReturnFalse(game::roles::ISettlerRole *self, int unused);
uint32_t CC_THISCALL S4R_ISettlerRole_BaseReturnZero23(game::roles::ISettlerRole *self);
uint32_t CC_THISCALL S4R_ISettlerRole_BaseReturnZero24(game::roles::ISettlerRole *self, int unused);
uint32_t CC_THISCALL S4R_ISettlerRole_BaseReturnZero25(game::roles::ISettlerRole *self, int unused);
uint32_t CC_THISCALL S4R_ISettlerRole_BaseReturnZero26(game::roles::ISettlerRole *self, int unused);
int CC_THISCALL S4R_ISettlerRole_BaseReturnArg(game::roles::ISettlerRole *self, int value);
game::roles::ISettlerRole *CC_THISCALL S4R_ISettlerRole_ScalarDeleting(game::roles::ISettlerRole *self, unsigned flags);
void CC_THISCALL S4R_ISettlerRole_BaseStepBody(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler);
uint32_t CC_THISCALL S4R_ISettlerRole_SettlerGoalCheck(void *unusedEcx, game::simulation::ObjectBase *settler); /* 0x459880 (static; ret 4) */
void CC_THISCALL S4R_ISettlerRole_StartSettlerStep(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, uint32_t value); /* 0x45CC70 (ret 8) */

/* 0x453C50 (thiscall on the settler; flag, a, b; ret 0xC; rebuilt as CSettler::ChangeType: flag is the new type), called by the carrier role,
   the net input loop and the eco sector tables with (1, 1, 0) or the old flag byte */
namespace game::simulation {
class CSettler;
}
void CC_THISCALL S4R_CSettler_ChangeType(game::simulation::CSettler *self, unsigned newType, unsigned sendGoal, unsigned addToSector);
#define SettlerCallWithFlag(self, flag, a, b) S4R_CSettler_ChangeType(reinterpret_cast<game::simulation::CSettler *>(self), (flag), (a), (b))

#endif

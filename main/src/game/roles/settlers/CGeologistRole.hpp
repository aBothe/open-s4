/* game/roles/settlers/CGeologistRole.hpp - the geologist's settler role (RTTI CGeologistRole, vtable 0x5C7424), see s4.h.
   The object is 0x54 bytes (the factory at 0x456081 pushes 0x54): the 0x30 bytes of ISettlerRole, then the fields below.
   The flag word at +0x2C (not named by ISettlerRole) is read and set by the flag functions (slots 23 to 26).
   Only part of the role is rebuilt: the list at +0x34 (the constructor and the stream constructor Load are rebuilt; the
   destructor body 0x44C980 and the save are original; the dump 0x44CBD0 is rebuilt), the queue reset (slot 3) and the release step (slot 9) are rebuilt,
   the work step (slot 7), the logic step (slot 10) and the event handler (slot 14) are rebuilt; the state
   machine of slot 17 is still the original code.
   The layout of the list and the counters is from the constructor and the save: see the notes in the .cpp. */
#ifndef S4R_CGEOLOGISTROLE_HPP
#define S4R_CGEOLOGISTROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/tasks/EntityTaskList.hpp"

/* CGeologistRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CGeologistRole final : public ISelectableSettlerRole {
public:
    CGeologistRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CGeologistRole(Created) { Construct(); }
    ~CGeologistRole() override { DestroyBody(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CGeologistRole::TypeId());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CGeologistRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CGeologistRole::ResetQueue(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CGeologistRole::CreateWalk(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CGeologistRole::WorkStep(settler);
    } /* 7 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CGeologistRole::ReleaseStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CGeologistRole::LogicStep(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CGeologistRole::BeginWalk(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CGeologistRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CGeologistRole::Kind());
    } /* 18 */

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::geologistRole; } /* the role's type id (slot 0) */
    /* 0x44C8D0 (thiscall, no arguments; ret 0; returns this): the constructor. ISelectableSettlerRole::Construct (0x452C70),
       the byte +0x30 from the frame (BUGS.md row 138; stored as 0 here), the list sentinel of 0x20 bytes at +0x34, the
       dword +0x38 = 0, the vtable 0x5C7424. */
    CGeologistRole *Construct();

    /* 0x44CA90 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor (the save load).
       ISelectableSettlerRole::Load (0x452CC0) first, the byte +0x30 from the stale stream slot (BUGS.md row 140), the list
       sentinel, the vtable 0x5C7424, the version 1 check (settler exception), the entries via ReadEntityObject and
       EntityTaskList::PushBack, queueSkipCount, and the ints +0x3C to +0x4C (not +0x50, which only BeginWalk sets). */
    CGeologistRole &Load(io::stream::TextReader &stream);

    /* 0x44C950 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x629B9C) */
    int TypeId();

    /* 0x44C940 (thiscall, no arguments; ret 0): virtual slot 18, the geologist's kind number (0xC) */
    game::roles::SettlerRoleId Kind();

    /* 0x44CDC0 (thiscall, one argument: the settler; ret 4): virtual slot 11, the start of a walk: the settler's id goes to
       the word at +0x12, the position (+0x18) and the fields +0x3C to +0x4C are cleared, the settler's flags get 0x32000
       and the walk's cleanup (0x526010) runs on the settler; field +0x50 becomes 0xC1 */
    void BeginWalk(game::simulation::ObjectBase *settler);

    /* 0x44CE10 (thiscall, one argument: the settler; ret 4; returns the walk): virtual slot 5, a walk of type 0 for the
       settler's kind (byte +0x20 >> 4), started with (-1, 0) through the walk's virtual slot 2 */
    game::movement::CWalking *CreateWalk(game::simulation::ObjectBase *settler);

    /* 0x44CD50 (virtual slot 3; thiscall, one argument: the settler; ret 4): the queue reset. The settler's walk registration
       (0x526010, cdecl), then, when this role's queue has entries, the settler's mark word +0x48 = 0xFFFF and its queue ref +0x58
       = &queue; the settler's cursor +0x5C becomes the first node (or 0 when the queue ref is 0), moved on by queueSkipCount nodes, and
       queueSkipCount ends at 0. Field +0x50 becomes 0xC1. */
    void ResetQueue(game::simulation::ObjectBase *settler);

    /* 0x44D1B0 (virtual slot 9; thiscall, one argument: the settler; ret 4): the step after a release. The settler's cursor (+0x5C)
       moves to the next node; at the sentinel it goes to the first node when the queue ref (+0x58) is set, else 0. Then the
       logic step (virtual slot 10, 0x44CF40) runs with the settler. */
    void ReleaseStep(game::simulation::ObjectBase *settler);

    /* 0x44CE40 (virtual slot 7; thiscall, one argument: the settler; ret 4): the work step (the name is from its use). State 6:
       the settler's step byte (+0x45) is cleared and the base step (slot 4) runs. States 13 and 31: the release step (slot 9).
       State 16: when the target is set, ReportDeposits runs, the target's cell mark is cleared and the target is reset; then the
       release step. Other states: nothing. */
    void WorkStep(game::simulation::ObjectBase *settler);

    /* 0x44D940 (thiscall, one argument: the settler; ret 4; eax is not read by its only caller, WorkStep): the geologist's report of
       the deposits around the settler. The cell above the settler selects a base code (0xC2, 0xC5, 0xC8, 0xCB or 0xCE) and a level;
       0x40E8D0 marks that cell on the deco manager; a ring search counts the deco objects of the base code's kind around the settler,
       and the messages 0x77F to 0x783 (4 or fewer) or 0x78F to 0x793 (5 or more) are shown. The steps are in the .cpp. */
    void ReportDeposits(game::simulation::ObjectBase *settler);

    /* 0x44CF40 (virtual slot 10; thiscall, one argument: the settler; ret 4): the logic step. A walk check (0x452F40) first; then the
       settler's cursor is set from its task record (0x459020) and the state switch runs: states 7 and 10 walk to the target (the
       target position from the task's step, then WalkTo and state 6); 13 walks the queue (0x44D550, else the queue entries and the
       0x44D530 call when the counter passes 0x38); 16 and 17 set the settler's action and register it; 24 calls the target object's
       slot 32; 31 checks the two cells at the settler's position (0x44D7C0) and otherwise clears the target's mark and steps the
       queue. Other states: nothing. */
    void LogicStep(game::simulation::ObjectBase *settler);

    /* 0x44D530 (thiscall, one argument: the settler; ret 4): the state becomes 0x11, the settler registers for the logic
       update with 1. Called by LogicStep (state 13). */
    void EnterWaitState(game::simulation::ObjectBase *settler);

    /* 0x44D200 (virtual slot 14; thiscall, two arguments: the settler, the event; ret 8): the goal event handler. Sets field +0x50 to
       0xC1, then by the event type: 7 (the goal of the settler's kind, the flags, the AI call), 17 (the target position, through the
       CEventHelper::Take and the goal of kind), 24 (the target object's goal and the removal from the selection), 25 (the entity's
       report, walk and flags). Other types: the settler is registered for the logic step unless its flag 0x20000000 is set. */
    void HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);

    /* 0x452D90 (thiscall, no arguments; ret 0): virtual slot 23, the flag word at +0x2C */
    uint32_t Flags();

    /* 0x452DA0 (thiscall, one argument: the value; ret 4): virtual slot 24, the flag word at +0x2C = value (16 bits) */
    uint32_t SetFlags(uint32_t value);

    /* 0x452DB0 (thiscall, one argument: the bits; ret 4): virtual slot 25, the flag word |= bits; returns the word */
    uint32_t AddFlags(uint32_t bits);

    /* 0x452DD0 (thiscall, one argument: the bits; ret 4): virtual slot 26, the flag word &= ~bits; returns the word */
    uint32_t ClearFlags(uint32_t bits);

    /* 0x44CBD0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump 0x452D30
       (ISelectableSettlerRole::Dump, called directly), then the queue's size, each queue entry's dump (slot 1), the index of
       the owner's cursor in the queue (see the .cpp), and the ints +0x3C to +0x4C */
    void Dump(io::stream::TextWriter &stream);

    /* the word at +0x2C (the walk's byte2C and byte2D together) */
    uint16_t &Word2C();

    /* 0x44C980 (thiscall, no arguments; ret 0): the destructor body. Stores the vtable 0x5C7424, unregisters the kind object
       (0x526040), clears the target's marks (ClearTargetMark, when the target +0x18 is not 0) and zeroes it, frees the list nodes
       and the sentinel (0x5AFEF6; the count at +0x38 drops for each node), then ResetBaseVtable (0x452CB0). The EH frame of the
       original (0x5B3473) is not reproduced: it has no catch block. */
    void DestroyBody();

    /* 0x44D550 (thiscall, one argument: the settler; ret 4; returns al): the search of the target cell of the walk. Up to 0x40
       spiral offsets from spiralBase are tested by CellTest; the best candidate by the metric is marked and becomes the target. */
    static bool CellTest(int x, int y, int cellIsAbove, bool requireFlag20);
    bool SearchTarget(game::simulation::ObjectBase *settler);
    /* 0x44D890 (thiscall, one argument: the settler; ret 4; returns al): true when the settler's cell is free (see the .cpp); else
       SearchTarget runs with this and the answer is false. The name is a guess. */
    bool CellFreeOrSearchTarget(game::simulation::ObjectBase *settler);

    /* 0x44C960 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. Runs
       DestroyBody; the object is freed only when bit 0 of the flags is set. */
    CGeologistRole *ScalarDeleting(unsigned flags);

    /* the fields after the settler role's 0x30 bytes (constructor 0x44C8D0, the save 0x44CBD0) */
    game::tasks::EntityTaskList queue; /* +0x30: the role's task list */
    int      targetCellX;   /* +0x3C: the x of the best cell found by SearchTarget; cleared by BeginWalk */
    int      targetCellY;   /* +0x40: the y of that cell; cleared by BeginWalk */
    int      searchRounds;  /* +0x44: the spiral rounds of SearchTarget (state 13 gives up above 0x38); cleared by BeginWalk */
    int      spiralBase;    /* +0x48: the first spiral index of the round, +0x40 per round; cleared by BeginWalk */
    int      rotationStep;  /* +0x4C: a counter 0 to 5 that state 31 advances; cleared by BeginWalk */
    int      reportedBase;  /* +0x50: the deposit base code last reported by ReportDeposits; 0xC1 (none) after BeginWalk */
};

/* the class adds fields to ISettlerRole (which has fields), so it is not standard layout; the offsets are the original's */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
static_assert(offsetof(CGeologistRole, queue) == 0x30, "queue");
static_assert(offsetof(CGeologistRole, targetCellX) == 0x3C, "targetCellX");
static_assert(offsetof(CGeologistRole, targetCellY) == 0x40, "targetCellY");
static_assert(offsetof(CGeologistRole, searchRounds) == 0x44, "searchRounds");
static_assert(offsetof(CGeologistRole, spiralBase) == 0x48, "spiralBase");
static_assert(offsetof(CGeologistRole, rotationStep) == 0x4C, "rotationStep");
static_assert(offsetof(CGeologistRole, reportedBase) == 0x50, "reportedBase");
#pragma clang diagnostic pop
static_assert(sizeof(CGeologistRole) == 0x54, "the geologist object is 0x54 bytes");

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CGeologistRole *CC_THISCALL S4R_CGeologistRole_Construct(game::roles::settlers::CGeologistRole *self);
void *CC_THISCALL S4R_CGeologistRole_Load(game::roles::settlers::CGeologistRole *self, void *stream);
int CC_THISCALL S4R_CGeologistRole_TypeId(game::roles::settlers::CGeologistRole *self);
int CC_THISCALL S4R_CGeologistRole_Kind(game::roles::settlers::CGeologistRole *self);
void CC_THISCALL S4R_CGeologistRole_BeginWalk(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler);
game::movement::CWalking *CC_THISCALL S4R_CGeologistRole_CreateWalk(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler);
uint32_t CC_THISCALL S4R_CGeologistRole_Flags(game::roles::settlers::CGeologistRole *self);
uint32_t CC_THISCALL S4R_CGeologistRole_SetFlags(game::roles::settlers::CGeologistRole *self, uint32_t value);
uint32_t CC_THISCALL S4R_CGeologistRole_AddFlags(game::roles::settlers::CGeologistRole *self, uint32_t bits);
uint32_t CC_THISCALL S4R_CGeologistRole_ClearFlags(game::roles::settlers::CGeologistRole *self, uint32_t bits);
game::roles::settlers::CGeologistRole *CC_THISCALL S4R_CGeologistRole_ScalarDeleting(game::roles::settlers::CGeologistRole *self, unsigned flags); /* 0x44C960 */
void CC_THISCALL S4R_CGeologistRole_ResetQueue(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler); /* 0x44CD50, ret 4 */
void CC_THISCALL S4R_CGeologistRole_ReleaseStep(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler); /* 0x44D1B0, ret 4 */
void CC_THISCALL S4R_CGeologistRole_Dump(game::roles::settlers::CGeologistRole *self, void *stream); /* 0x44CBD0, ret 4 */
void CC_THISCALL S4R_CGeologistRole_WorkStep(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler); /* 0x44CE40, ret 4 */
void CC_THISCALL S4R_CGeologistRole_LogicStep(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler); /* 0x44CF40, ret 4 */
void CC_THISCALL S4R_CGeologistRole_EnterWaitState(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler); /* 0x44D530, ret 4 */
void CC_THISCALL S4R_CGeologistRole_HandleEvent(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev); /* 0x44D200, ret 8 */

bool CC_STDCALL S4R_CGeologistRole_CellTest(int x, int y, int cellIsAbove, uint8_t requireFlag20);
bool CC_THISCALL S4R_CGeologistRole_SearchTarget(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler);
bool CC_THISCALL S4R_CGeologistRole_CellFreeOrSearchTarget(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler); /* 0x44D890 (ret 4) */
void CC_THISCALL S4R_CGeologistRole_DestroyBody(game::roles::settlers::CGeologistRole *self);
void CC_THISCALL S4R_CGeologistRole_ReportDeposits(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler); /* 0x44D940, ret 4 */

#endif

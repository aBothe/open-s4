/* game/roles/settlers/CPioneerRole.hpp - the pioneer settler role (RTTI CPioneerRole, vtable 0x5C7CB0). It is the forester's
   role: the forester's jobs (JOB_FORESTER_CHECKIN, JOB_FORESTER_PLANT) and the forester's building use this role's
   code (settler kind 7, SETTLER_FORESTER). See s4.h. */
#ifndef S4R_CPIONEERROLE_HPP
#define S4R_CPIONEERROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/tasks/EntityTaskList.hpp"

/* CPioneerRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CPioneerRole final : public ISelectableSettlerRole {
public:
    CPioneerRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CPioneerRole(Created) { Construct(); }
    ~CPioneerRole() override { Destruct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CPioneerRole::ReturnGlobal629FC4());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CPioneerRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CPioneerRole::ReregisterAndPopQueue(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CPioneerRole::MakeWalker(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CPioneerRole::DispatchReleaseState(settler);
    } /* 7 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CPioneerRole::ReleaseStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CPioneerRole::LogicUpdate(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CPioneerRole::PrepareWalk(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CPioneerRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CPioneerRole::ReturnEleven());
    } /* 18 */

    static int32_t &GlobalReturned() { return reinterpret_cast<int32_t &>(::game::persistence::PersistentClassIds::pioneerRole); } /* the value ReturnGlobal629FC4 returns (guess: a role id) */
    /* 0x4512B0 (thiscall, one argument: the settler; ret 4; virtual slot 11): settlerId = the settler's id (+8); the settler's
       field14 gets the flags 0x32000; then the cdecl registration of CWalking (0x526010). The name is a guess. */
    void PrepareWalk(game::simulation::ObjectBase *settler);
    /* 0x451250 (thiscall, one argument: the walker; ret 4; virtual slot 3): the cdecl re-registration (0x526010, hooked as
       CWalking::Reregister) of the walker; then the walker's word +0x48 becomes 0xFFFF and its dword +0x58 points at this
       role's +0x40 when this role's dword +0x48 is nonzero; the walker's +0x5C gets the value of the list at +0x58, and
       the list is stepped as many times as this role's byte +0xC, which is then 0. The name is a guess. */
    void ReregisterAndPopQueue(game::simulation::ObjectBase *walker);
    /* 0x450DA0 (thiscall, no arguments; ret 0; returns this): the constructor. ISelectableSettlerRole::Construct (0x452C70),
       the byte +0x40 from the frame (see BUGS.md row 138; stored as 0 here), a list sentinel of 0x20 bytes at +0x44, the
       dwords +0x30 and +0x34 = -1, +0x38, +0x3C, +0x48 and +0x18 = 0, the vtable 0x5C7CB0. */
    CPioneerRole *Construct();

    /* 0x450F80 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor (the save load).
       ISelectableSettlerRole::Load (0x452CC0) first, the byte +0x40 from the stale stream slot (BUGS.md row 140), the list
       sentinel at +0x44, the dword +0x48 = 0, the vtable 0x5C7CB0, the version 1 check (settler exception), the ints +0x30
       to +0x3C, the entries via ReadEntityObject and EntityTaskList::PushBack (the list counts them), queueSkipCount.
       The EH cleanup frame of the original (0x5B35E3) is not rebuilt. */
    CPioneerRole &Load(io::stream::TextReader &stream);

    /* 0x450E40 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. Its body
       0x450E60 is still the original (EH frame, called by address); the object is freed only when bit 0 of the flags is set. */
    CPioneerRole *ScalarDeleting(unsigned flags);

    /* 0x450E60 (thiscall, no arguments; ret 0): the destructor body, called by ScalarDeleting. Sets the vtable to this role's,
       unregisters the settler from the walker (0x526040, unless its flag Held is set), releases the cell mark of targetPos
       (bit 0x20), calls slot 31 of the target object (kind Vehicle or VehicleAlt) with the settler's id, frees the task list
       node by node and the sentinel, then ISelectableSettlerRole::ResetBaseVtable. The EH frame of the original has only a
       cleanup handler (0x5B35C3), so it is not reproduced. */
    void Destruct();

    /* 0x4512E0 (thiscall, one argument: the settler; ret 4; virtual slot 5): creates the settler's walker (0x5257F0 with
       type 0 and the settler's player, the byte at +0x20 shifted by 4), calls its slot 2 (CWalking::SetPosition) with
       (-1, 0) and returns the walker. The this pointer is not read. */
    void *MakeWalker(game::simulation::ObjectBase *settler);

    /* 0x450E20 (thiscall, no arguments; ret 0; virtual slot 18): returns the constant 11 */
    int32_t ReturnEleven();

    /* 0x450E30 (thiscall, no arguments; ret 0; virtual slot 0): returns the global at 0x629FC4 (not named yet) */
    int32_t ReturnGlobal629FC4();

    /* 0x451600 (virtual slot 9; thiscall, one argument: the settler; ret 4): the step after a release. The settler's cursor
       (+0x5C) moves to the next node; at the sentinel it goes to the first node when the queue ref (+0x58) is set, else 0.
       Then the logic step (virtual slot 10, LogicUpdate) runs with the settler. */
    void ReleaseStep(game::simulation::ObjectBase *settler);

    /* 0x451310 (thiscall, one argument: the settler; ret 4): virtual slot 7, a switch on the role's state (byte +0x04). State 6
       clears the settler's stepRemaining and runs the base step (slot 4, 0x458F20) on the settler; states 13 and 16 set the
       settler's task (13: the first node of its list, or null; 16: the 0x451CC0 call, then the next node) and run ReleaseStep;
       state 31 runs ReleaseStep. Other states do nothing. The name is a guess. */
    void DispatchReleaseState(game::simulation::ObjectBase *settler);

    /* 0x451CC0 (ecx not read; one stack argument: the settler; ret 4): the object at 0x5F916C gets its slot 7 with the settler's x, y
       and player, then bit 0x20 of the cell flag byte at y * width + x is cleared (the cell flags at 0x681CF0). Static. Called by
       DispatchReleaseState (state 16). */
    static void ClearCellMark(game::simulation::ObjectBase *settler);

    /* 0x451990 (thiscall, one argument: the settler; ret 4; bool in al): the search for a work cell near the settler, in the
       (dx, dy) pairs from spiralBase on (32 of them). A cell of the settler's sector that CellCheck accepts is scored; the best
       one gets the cell mark 0x20, becomes targetPos, and checkRounds is cleared, spiralBase % 6. Returns false when no cell was found.
       Called by LogicUpdate (state 0xD). */
    bool FindWorkCell(game::simulation::ObjectBase *settler);

    /* 0x451BA0 (ecx not read; four stack arguments: x, y, the settler, the flag; ret 0x10; bool in al): whether the cell x, y
       is a place for the settler: the same sector as the settler's cell, no mark (the mask 0xB9 with the flag, else 0x99),
       and, with the flag, no cell word. An unowned cell is accepted; an owned one is accepted when the owner's team differs
       from the settler's, and then the cell's bit 15 (the high bit of word2) decides. Static. */
    static bool CellCheck(int x, int y, game::simulation::ObjectBase *settler, int flag);

    /* 0x4513E0 (thiscall, one argument: the settler; ret 4): the logic step of the settler (the state switch on the
       role's state byte at +0x04). Virtual slot 10. */
    void LogicUpdate(game::simulation::ObjectBase *settler);

    /* 0x451650 (thiscall, two arguments: the settler, the event; ret 8): the goal events of the pioneer (types 7, 9, 0x11,
       0x18, 0x19; other events are passed on through the settler's flags 0x20000000 and 0x470C70). Virtual slot 14. */
    void HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev);

    /* 0x4510F0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump 0x452D30
       (ISelectableSettlerRole::Dump, called directly), then the ints +0x30 to +0x3C, the queue's size, each queue entry's
       dump and the index of the owner's cursor (see the .cpp) */
    void Dump(io::stream::TextWriter &stream);

    /* the base class ends at 0x30 (its size is padded to the int alignment) */
    int      workPlaceX;    /* +0x30: the x of the work place (0x11 event) */
    int      workPlaceY;    /* +0x34: the y of the work place */
    int      checkRounds;    /* +0x38: the check rounds of the 0xD state (state CHECK gives up above 0x1C) */
    int      spiralBase;    /* +0x3C: the first spiral index of a round (+0x20 per round, % 6 after a found cell) */
    game::tasks::EntityTaskList queue; /* +0x40: the role's task list */
};

static_assert(offsetof(CPioneerRole, workPlaceX) == 0x30, "workPlaceX");
static_assert(offsetof(CPioneerRole, spiralBase) == 0x3C, "spiralBase");
static_assert(offsetof(CPioneerRole, queue) == 0x40, "queue");

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CPioneerRole *CC_THISCALL S4R_CPioneerRole_Construct(game::roles::settlers::CPioneerRole *self);
void *CC_THISCALL S4R_CPioneerRole_Load(game::roles::settlers::CPioneerRole *self, void *stream);
void CC_THISCALL S4R_CPioneerRole_LogicUpdate(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CPioneerRole_HandleEvent(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);
int32_t CC_THISCALL S4R_CPioneerRole_ReturnEleven(game::roles::settlers::CPioneerRole *self);
int32_t CC_THISCALL S4R_CPioneerRole_ReturnGlobal629FC4(game::roles::settlers::CPioneerRole *self);
void CC_THISCALL S4R_CPioneerRole_ReleaseStep(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler); /* 0x451600, ret 4 */
void CC_THISCALL S4R_CPioneerRole_DispatchReleaseState(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler); /* 0x451310, ret 4 */
void CC_THISCALL S4R_CPioneerRole_ClearCellMark(void *ecx, game::simulation::ObjectBase *settler); /* 0x451CC0, ret 4 (ecx not read) */
bool CC_THISCALL S4R_CPioneerRole_FindWorkCell(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler); /* 0x451990, ret 4 */
bool CC_THISCALL S4R_CPioneerRole_CellCheck(void *ecx, int x, int y, game::simulation::ObjectBase *settler, int flag); /* 0x451BA0, ret 0x10 (ecx not read) */
void CC_THISCALL S4R_CPioneerRole_Dump(game::roles::settlers::CPioneerRole *self, void *stream); /* 0x4510F0, ret 4 */

void CC_THISCALL S4R_CPioneerRole_PrepareWalk(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler); /* 0x4512B0 */
void CC_THISCALL S4R_CPioneerRole_ReregisterAndPopQueue(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *walker); /* 0x451250 */
void *CC_THISCALL S4R_CPioneerRole_MakeWalker(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler); /* 0x4512E0, ret 4 */
void CC_THISCALL S4R_CPioneerRole_Destruct(game::roles::settlers::CPioneerRole *self); /* 0x450E60, ret 0 */
game::roles::settlers::CPioneerRole *CC_THISCALL S4R_CPioneerRole_ScalarDeleting(game::roles::settlers::CPioneerRole *self, unsigned flags); /* 0x450E40 */

#endif

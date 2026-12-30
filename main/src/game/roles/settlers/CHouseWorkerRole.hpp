/* game/roles/settlers/CHouseWorkerRole.hpp - the house worker settler role (RTTI CHouseWorkerRole, vtable 0x5C7890), see s4.h.
   The shared role of the production workers (stone cutter, woodworker, sawmill worker and others, per the game) and
   candidate for the planter (PLANTER, role id 6; see RoleCatalog.hpp). Raw offsets used for the fields the base
   interface does not name: +0x24 and +0x28 (floats, the walk target), +0x2C and +0x30 (floats, the walk step).
   In this class the base interface's byte at +0x2C is a float (the walk step). */
#ifndef S4R_CHOUSEWORKERROLE_HPP
#define S4R_CHOUSEWORKERROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"

/* CHouseWorkerRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CHouseWorkerRole final : public ISettlerRole {
public:
    CHouseWorkerRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CHouseWorkerRole(Created);                              /* the factory case HOUSE_WORKER of CreateRole: the base constructor, then the walk step is zeroed */

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CHouseWorkerRole::TypeId());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CHouseWorkerRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CHouseWorkerRole::UnregisterWalk(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CHouseWorkerRole::MakeWalker(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CHouseWorkerRole::TickStep(settler);
    } /* 7 */
    void VirtualWalkAdvance(game::simulation::ObjectBase *settler) override
    {
        this->CHouseWorkerRole::WalkAdvance(settler);
    } /* 8 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CHouseWorkerRole::PopAndUpdate(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CHouseWorkerRole::LogicUpdate(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CHouseWorkerRole::ClearWalk(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CHouseWorkerRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CHouseWorkerRole::Kind());
    } /* 18 */

    static int &GlobalTypeId() { return ::game::persistence::PersistentClassIds::houseWorkerRole; } /* the role's type id (slot 0), the global read by 0x44EEC0 */
    /* 0x44F3D0 (thiscall, one argument: the settler; ret 4): the logic step, the state switch on the role's state byte
       at +0x04 (states 0 to 5, 0xA, 0x11, 0x18; the original indexes the jump table with the state directly). Virtual slot 10. */
    void LogicUpdate(game::simulation::ObjectBase *settler);

    /* 0x44F720 (thiscall, two arguments: the settler, the event; ret 8): the goal events (types 1, 3, 4, 9; other events
       are passed on through the settler's flags 0x20000000 and the manager). Virtual slot 14. */
    void HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev);

    /* 0x44F6F0 (thiscall, one argument: the settler; ret 4): takes the next settler of the role's queue (+0x5C) and runs
       the logic step (slot 10), or sets the state to 0x11 when the queue is empty. Virtual slot 9. */
    void PopAndUpdate(game::simulation::ObjectBase *settler);

    /* 0x44F449 (state 0 of the logic step): the walk target from the role's offsets (+0x0E, +0x10 as the signed
       x and y), with the floats at +0x24 and +0x28, computed with the cell metric (12 and 24). */
    void WalkTarget(game::simulation::ObjectBase *settler);

    /* 0x44F010 (thiscall, one argument: the settler; ret 4): the walk's cleanup of the settler (0x526010). Virtual slot 3. */
    void UnregisterWalk(game::simulation::ObjectBase *settler);

    /* 0x44F020 (thiscall, one argument: the settler; ret 4): the cleanup (0x526010), then the walk floats +0x24 and +0x28 are
       zeroed. Virtual slot 11. */
    void ClearWalk(game::simulation::ObjectBase *settler);
    /* 0x44ED80 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. ISettlerRole::Load (0x458710) runs
       first; its unwind action is ISettlerRole::SetVtableOnly (0x444C30). Then the vtable 0x5C7890 and the version (must be 1; else
       the invalid-map exception), then the two float tokens of the walk step: x (+0x2C) and y (+0x30). */
    CHouseWorkerRole *ConstructForLoad(io::stream::TextReader &stream);

    /* 0x44F040 (thiscall, one argument: the settler; ret 4): makes the walker of the settler's player (0x5257F0 with the
       type 1 and the player), calls the walker's slot 2 with (-1, 0) and returns the walker. Virtual slot 5. */
    void *MakeWalker(game::simulation::ObjectBase *settler);

    /* 0x44EEC0 (thiscall, no arguments; ret 0): virtual slot 0, the role's type id (the global at 0x629CE8, read as it is) */
    int TypeId();

    /* 0x44EEB0 (thiscall, no arguments): the constant 4 (the role's kind size). Virtual slot 18. */
    game::roles::SettlerRoleId Kind();

    /* 0x44F070 (thiscall, one argument: the settler; ret 4): the per-tick step of the settler's task: the base step
       (0x458CE0), then the state switch (states 0 to 6) on the role's bytes +6 and +7 (the work counters), the manager
       of the work place (its slot 14) and the object's slot 6 with -1. Virtual slot 7. */
    void TickStep(game::simulation::ObjectBase *settler);

    /* 0x44F300 (thiscall, one argument: the settler; ret 4): the walk advance. State 0: the settler's byte +0x24 becomes
       (frame + elapsedTicks) mod frames (1 if that is 0 and frames > 1), then the walk floats +0x24 and +0x28 are added the
       floats +0x2C and +0x30 elapsedTicks times. State 4: frame - elapsedTicks (0 if not positive). State 5: frame + elapsedTicks when
       below frames, else frames - 1. Other states: nothing. Virtual slot 8. */
    void WalkAdvance(game::simulation::ObjectBase *settler);

    /* 0x44EEF0 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump 0x458920 runs first, then
       ' ' 1 ' ', the float bits of +0x2C and of +0x30 (walkStepX, walkStepY) through OutFloatBits (each ' ' float ' '). */
    void Dump(io::stream::TextWriter &stream);

    /* the release step of the role (virtual slot 9, 0x451600-style, one argument): the walk is done for this tick */
    void ReleaseStep(game::simulation::ObjectBase *settler);

    /* 0x44EED0 (thiscall, one argument: the flags; ret 4): the scalar deleting destructor. Sets the vtable back to the
       base interface (0x5C67A8, as 0x44ED70 does) and frees the object when the flag's bit 0 is set (0x5AFEF6).
       Virtual slot 2. */
    void Destroy(unsigned flags);

    float walkStepY;   /* +0x30: the house worker's walk step, y (the base has the walk target and the step x) */
};

static_assert(offsetof(CHouseWorkerRole, state) == 0x04, "state");
static_assert(offsetof(CHouseWorkerRole, walkStepY) == 0x30, "walkStepY");

}
}
}

/* the hook entries (thiscall) */
int CC_THISCALL S4R_CHouseWorkerRole_TypeId(game::roles::settlers::CHouseWorkerRole *self);
void CC_THISCALL S4R_CHouseWorkerRole_LogicUpdate(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CHouseWorkerRole_HandleEvent(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);
void CC_THISCALL S4R_CHouseWorkerRole_PopAndUpdate(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CHouseWorkerRole_UnregisterWalk(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CHouseWorkerRole_ClearWalk(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler);
game::roles::settlers::CHouseWorkerRole *CC_THISCALL S4R_CHouseWorkerRole_ConstructForLoad(game::roles::settlers::CHouseWorkerRole *self, void *stream); /* 0x44ED80 (ret 4; returns this) */
void *CC_THISCALL S4R_CHouseWorkerRole_MakeWalker(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler);
int CC_THISCALL S4R_CHouseWorkerRole_Kind(game::roles::settlers::CHouseWorkerRole *self);
game::roles::settlers::CHouseWorkerRole *CC_THISCALL S4R_CHouseWorkerRole_ScalarDeleting(game::roles::settlers::CHouseWorkerRole *self, unsigned flags);
void CC_THISCALL S4R_CHouseWorkerRole_TickStep(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CHouseWorkerRole_WalkAdvance(game::roles::settlers::CHouseWorkerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CHouseWorkerRole_Dump(game::roles::settlers::CHouseWorkerRole *self, io::stream::TextWriter *stream); /* 0x44EEF0, ret 4 */

#endif

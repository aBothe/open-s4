/* game/roles/settlers/CHunterRole.hpp - the hunter's settler role (RTTI CHunterRole, vtable 0x5C79F8), see s4.h.
   The fields are those of the settler role interface (ISettlerRole.hpp). */
#ifndef S4R_CHUNTERROLE_HPP
#define S4R_CHUNTERROLE_HPP

#include "msvc6.h"
#include "game/persistence/PersistentClassIds.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"

/* CHunterRole.cpp */

namespace game {
namespace simulation {
class MovingEntity;
}
namespace roles {
namespace settlers {

class CHunterRole final : public ISettlerRole {
public:
    CHunterRole() {}                                   /* the load path: the loaders fill the fields */
    explicit CHunterRole(Created) { Construct(); }

    /* the slots this role overrides, in the table's order */
    int VirtualTypeId() override
    {
        return static_cast<int>(this->CHunterRole::ReturnGlobal());
    } /* 0 */
    void VirtualDump(io::stream::TextWriter &stream) override
    {
        this->CHunterRole::Dump(stream);
    } /* 1 */
    void VirtualReregisterWalk(game::simulation::ObjectBase *settler) override
    {
        this->CHunterRole::ReregisterWalker(settler);
    } /* 3 */
    void *VirtualMakeWalker(game::simulation::ObjectBase *settler) override
    {
        return this->CHunterRole::MakeWalker(settler);
    } /* 5 */
    void VirtualJobStep(game::simulation::ObjectBase *settler) override
    {
        this->CHunterRole::WorkStep(settler);
    } /* 7 */
    void VirtualWalkAdvance(game::simulation::ObjectBase *settler) override
    {
        this->CHunterRole::ReduceFrame(static_cast<game::simulation::MovingEntity *>(settler));
    } /* 8 */
    void VirtualReleaseStep(game::simulation::ObjectBase *settler) override
    {
        this->CHunterRole::QueueStep(settler);
    } /* 9 */
    void VirtualLogicStep(game::simulation::ObjectBase *settler) override
    {
        this->CHunterRole::LogicStep(settler);
    } /* 10 */
    void VirtualAssign(game::simulation::ObjectBase *settler) override
    {
        this->CHunterRole::ReregisterWalkerClearMark(settler);
    } /* 11 */
    void VirtualHandleEvent(game::simulation::ObjectBase *settler, void *event) override
    {
        this->CHunterRole::HandleEvent(settler, static_cast<game::roles::RoleEvent *>(event));
    } /* 14 */
    uint8_t VirtualRelease(game::simulation::ObjectBase *settler, int value) override
    {
        return this->CHunterRole::Release(settler, value);
    } /* 16 */
    int VirtualRoleId() override
    {
        return static_cast<int>(this->CHunterRole::ReturnEight());
    } /* 18 */

    static int32_t &GlobalReturned() { return reinterpret_cast<int32_t &>(::game::persistence::PersistentClassIds::hunterRole); } /* the value ReturnGlobal returns (guess: a role id) */
    /* 0x4502B0 (thiscall, two arguments: the settler, the event; ret 8): the goal events of the hunter (types 1, 5, 9,
       other events are logged and passed on to the settler's flags) */
    void HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev);

    /* 0x450460 (thiscall, two arguments: the settler, the value; ret 8): the release of the settler's cell, then the
       role's base release (0x459470). Called for event type 9 with the value -1. */
    uint8_t Release(game::simulation::ObjectBase *settler, int value);

    /* 0x44F9D0 (thiscall, no arguments; ret 0; virtual slot 18): returns 8 (the name is a guess from the value) */
    int32_t ReturnEight();

    /* 0x44F9E0 (thiscall, no arguments; ret 0; virtual slot 0): returns the global at 0x629D44 (not named yet) */
    int32_t ReturnGlobal();

    /* 0x44FA70 (thiscall, one argument: the walker object; ret 4; virtual slot 3): passes the argument to the cdecl
       registration of CWalking (0x526010, Reregister) and returns nothing. The role's object is not read here. */
    void ReregisterWalker(void *walker);

    /* 0x44FA80 (thiscall, one argument: the walker; ret 4; virtual slot 11): the cdecl registration of CWalking
       (0x526010), then byte2C (the mark, +0x2C) is cleared. The name is a guess. */
    void ReregisterWalkerClearMark(void *walker);

    /* 0x44FFB0 (thiscall, one argument: the settler; ret 4; virtual slot 8): for the states 4 and 0x15 the settler's animation
       frame (MovingEntity::frame, +0x24 of the settler) is reduced by the role's elapsedTicks: frame - elapsedTicks (as bytes) when the frame is
       larger, else 0. Any other state: the trace "HunterJob - Update unknown task" (0x629E90) and nothing else. */
    void ReduceFrame(game::simulation::MovingEntity *settler);

    /* 0x44FAD0 (thiscall, one argument: the settler; ret 4; returns bool): the chase check. With no target (the word at +0x22 is
       zero) it is false. When the object of that id is missing it traces "No more animal in chasing mode" (0x629D64), sets the
       task to none (SetTask 0), releases the settler (ReleaseTarget) and is false; else it is true when the object's flags have
       the bits 0x03000000. */
    bool HasChaseTarget(game::simulation::ObjectBase *settler);

    /* 0x44FF50 (thiscall, one argument: the settler; ret 4): the release of the job's target. Does nothing unless the walk check
       (virtual slot 31) passes for the settler. Else SetTask(0), SetTarget(settler, the dword at +0x48 of the object of the word
       at +0x20) and GoalTable::Send(settler, its race, 0x4D). */
    void ReleaseTarget(game::simulation::ObjectBase *settler);

    /* 0x44FE80 (thiscall, one argument: the settler; ret 4): the hunter's harvest of the target at the task object's position
       (TaskObjectPos). Without a target, or when the target's cell and the settler's cell have different eco sectors (the high word
       of the tile record's +4), the target is released (ReleaseTarget). Otherwise SetTarget(settler, target) and the goal
       GoalTable::Lookup(race, 0xB5) is sent to the settler's slot 28 with the word 0xB5. The name is a guess from the use. */
    void Harvest(game::simulation::ObjectBase *settler);

    /* 0x44FAA0 (thiscall, one argument: the settler; ret 4; virtual slot 5): creates the settler's walker (0x5257F0 with
       type 1 and the settler's player, the byte at +0x20 shifted by 4), calls its slot 2 (CWalking::SetPosition) with
       (-1, 0) and returns the walker. The this pointer is not read. */
    void *MakeWalker(game::simulation::ObjectBase *settler);

    /* 0x450280 (thiscall, one argument: the settler; ret 4). Virtual slot 9: the queue step (the same code as the mushroom
       farmer's QueueStep). The current node moves to its next node; at the end of the list the role's state becomes 0x11,
       otherwise the logic step (slot 10) runs with the settler. */
    void QueueStep(game::simulation::ObjectBase *settler);
    /* 0x44FB30 (thiscall, one argument: the settler; ret 4). Virtual slot 7: the hunter's work step. Guarded by the walk check
       (virtual slot 31); the state switch (states 6, 13, 21 and 28) walks to the target object, kills or misses the animal,
       or releases the settler. See CHunterRole.cpp. */
    void WorkStep(game::simulation::ObjectBase *settler);
    /* 0x450000 (thiscall, one argument: the settler; ret 4). Virtual slot 10: the logic step (the states 4 to 28, see
       CHunterRole.cpp). The cursor of the settler's task is set first (0x459020). */
    void LogicStep(game::simulation::ObjectBase *settler);

    /* 0x44F930 (thiscall, no arguments; ret 0): the destructor body. Stores the vtable 0x5C67A8 (ISettlerRole) at +0 and nothing else. */
    void DtorBody();

    /* 0x44F9F0 (thiscall, one argument: the flags; ret 4; virtual slot 2): the scalar deleting destructor. Runs DtorBody, frees
       the object when bit 0 of the flags is set (game_delete, 0x5AFEF6) and returns this. */
    CHunterRole *ScalarDtor(uint32_t flags);

    /* 0x44FA10 (thiscall, one argument: the stream; ret 4): virtual slot 1, the debug dump. The base dump 0x458920
       (ISettlerRole, called by address), then ' ' 1 ' ' and ' ' the byte +0x2C (as int) ' ' */
    void Dump(io::stream::TextWriter &stream);
    /* 0x44F940 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. ISettlerRole::Load (0x458710) runs on
       this, under the unwind action ISettlerRole::SetVtableOnly (0x444C30); then the vtable 0x5C79F8, the version (must be 1) and the
       byte2C (read as a short, the low byte kept). */
    CHunterRole *ConstructForLoad(io::stream::TextReader &stream);
};

}
}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CHunterRole_HandleEvent(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);
void CC_THISCALL S4R_CHunterRole_Release(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler, int value);
int32_t CC_THISCALL S4R_CHunterRole_ReturnEight(game::roles::settlers::CHunterRole *self);
int32_t CC_THISCALL S4R_CHunterRole_ReturnGlobal(game::roles::settlers::CHunterRole *self);
void CC_THISCALL S4R_CHunterRole_ReregisterWalker(game::roles::settlers::CHunterRole *self, void *walker);
void CC_THISCALL S4R_CHunterRole_ReregisterWalkerClearMark(game::roles::settlers::CHunterRole *self, void *walker); /* 0x44FA80 */
void CC_THISCALL S4R_CHunterRole_ReduceFrame(game::roles::settlers::CHunterRole *self, game::simulation::MovingEntity *settler); /* 0x44FFB0, ret 4 */
void *CC_THISCALL S4R_CHunterRole_MakeWalker(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler); /* 0x44FAA0, ret 4 */
void CC_THISCALL S4R_CHunterRole_QueueStep(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler); /* 0x450280, ret 4 */
void CC_THISCALL S4R_CHunterRole_DtorBody(game::roles::settlers::CHunterRole *self); /* 0x44F930 (thiscall, ret 0) */
game::roles::settlers::CHunterRole *CC_THISCALL S4R_CHunterRole_ScalarDtor(game::roles::settlers::CHunterRole *self, uint32_t flags); /* 0x44F9F0 (thiscall, ret 4) */
game::roles::settlers::CHunterRole *CC_THISCALL S4R_CHunterRole_ConstructForLoad(game::roles::settlers::CHunterRole *self, void *stream); /* 0x44F940 (thiscall, ret 4) */
void CC_THISCALL S4R_CHunterRole_Dump(game::roles::settlers::CHunterRole *self, void *stream); /* 0x44FA10 (thiscall, ret 4) */
void CC_THISCALL S4R_CHunterRole_WorkStep(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler); /* 0x44FB30, ret 4 */
void CC_THISCALL S4R_CHunterRole_LogicStep(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler); /* 0x450000, ret 4 */
bool CC_THISCALL S4R_CHunterRole_HasChaseTarget(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler); /* 0x44FAD0, ret 4 */
void CC_THISCALL S4R_CHunterRole_ReleaseTarget(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler); /* 0x44FF50, ret 4 */
void CC_THISCALL S4R_CHunterRole_Harvest(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler); /* 0x44FE80, ret 4 */

#endif

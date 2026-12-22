/* game/roles/settlers/CHunterRole.hpp - the hunter's settler role (RTTI CHunterRole, vtable 0x5C79F8), see s4.h.
   The fields are those of the settler role interface (ISettlerRole.hpp). */
#ifndef S4R_CHUNTERROLE_HPP
#define S4R_CHUNTERROLE_HPP

#include "msvc6.h"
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

class CHunterRole : public ISettlerRole {
public:
    /* 0x4502B0 (thiscall, two arguments: the settler, the event; ret 8): the goal events of the hunter (types 1, 5, 9,
       other events are logged and passed on to the settler's flags) */
    void HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev);

    /* 0x450460 (thiscall, two arguments: the settler, the value; ret 8): the release of the settler's cell, then the
       role's base release (0x459470). Called for event type 9 with the value -1. */
    void Release(game::simulation::ObjectBase *settler, int value);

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
       frame (MovingEntity::frame, +0x24 of the settler) is reduced by the role's word8: frame - word8 (as bytes) when the frame is
       larger, else 0. Any other state: the trace "HunterJob - Update unknown task" (0x629E90) and nothing else. */
    void ReduceFrame(game::simulation::MovingEntity *settler);

    /* 0x44FAA0 (thiscall, one argument: the settler; ret 4; virtual slot 5): creates the settler's walker (0x5257F0 with
       type 1 and the settler's player, the byte at +0x20 shifted by 4), calls its slot 2 (CWalking::SetPosition) with
       (-1, 0) and returns the walker. The this pointer is not read. */
    void *MakeWalker(game::simulation::ObjectBase *settler);

    /* 0x450280 (thiscall, one argument: the settler; ret 4). Virtual slot 9: the queue step (the same code as the mushroom
       farmer's QueueStep). The current node moves to its next node; at the end of the list the role's state becomes 0x11,
       otherwise the logic step (slot 10) runs with the settler. */
    void QueueStep(game::simulation::ObjectBase *settler);

    /* 0x44F930 (thiscall, no arguments; ret 0): the destructor body. Stores the vtable 0x5C67A8 (ISettlerRole) at +0 and nothing else. */
    void DtorBody();

    /* 0x44F9F0 (thiscall, one argument: the flags; ret 4; virtual slot 2): the scalar deleting destructor. Runs DtorBody, frees
       the object when bit 0 of the flags is set (game_delete, 0x5AFEF6) and returns this. */
    CHunterRole *ScalarDtor(uint32_t flags);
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

#endif

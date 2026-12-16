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
};

}
}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CHunterRole_HandleEvent(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);
void CC_THISCALL S4R_CHunterRole_Release(game::roles::settlers::CHunterRole *self, game::simulation::ObjectBase *settler, int value);
int32_t CC_THISCALL S4R_CHunterRole_ReturnEight(game::roles::settlers::CHunterRole *self);
int32_t CC_THISCALL S4R_CHunterRole_ReturnGlobal(game::roles::settlers::CHunterRole *self);

#endif

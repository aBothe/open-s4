/* game/roles/settlers/CPioneerRole.hpp - the pioneer settler role (RTTI CPioneerRole, vtable 0x5C7CB0). It is the forester's
   role: the forester's jobs (JOB_FORESTER_CHECKIN, JOB_FORESTER_PLANT) and the forester's building use this role's
   code (settler kind 7, SETTLER_FORESTER). See s4.h. */
#ifndef S4R_CPIONEERROLE_HPP
#define S4R_CPIONEERROLE_HPP

#include "msvc6.h"
#include "game/ObjectBase.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"

/* CPioneerRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CPioneerRole : public ISettlerRole {
public:
    /* 0x4513E0 (thiscall, one argument: the settler; ret 4): the logic step of the settler (the state switch on the
       role's state byte at +0x04). Virtual slot 10. */
    void LogicUpdate(game::simulation::ObjectBase *settler);

    /* 0x451650 (thiscall, two arguments: the settler, the event; ret 8): the goal events of the pioneer (types 7, 9, 0x11,
       0x18, 0x19; other events are passed on through the settler's flags 0x20000000 and 0x470C70). Virtual slot 14. */
    void HandleEvent(game::simulation::ObjectBase *settler, RoleEvent *ev);

    /* the base class ends at 0x30 (its size is padded to the int alignment) */
    int      dword30;    /* +0x30: the x of the work place (0x11 event) */
    int      dword34;    /* +0x34: the y of the work place */
    int      dword38;    /* +0x38: a counter of the 0xD state (limit 0x1C) */
    int      dword3C;    /* +0x3C: the tiles walked by the counter (added 0x20 per step) */
};

static_assert(offsetof(CPioneerRole, dword30) == 0x30, "dword30");
static_assert(offsetof(CPioneerRole, dword3C) == 0x3C, "dword3C");

}
}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CPioneerRole_LogicUpdate(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CPioneerRole_HandleEvent(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);

#endif

/* game/roles/settlers/CPioneerRole.hpp - the pioneer settler role (RTTI CPioneerRole, vtable 0x5C7CB0). It is the forester's
   role: the forester's jobs (JOB_FORESTER_CHECKIN, JOB_FORESTER_PLANT) and the forester's building use this role's
   code (settler kind 7, SETTLER_FORESTER). See s4.h. */
#ifndef S4R_CPIONEERROLE_HPP
#define S4R_CPIONEERROLE_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/roles/RoleEvent.hpp"

/* CPioneerRole.cpp */

namespace game {
namespace roles {
namespace settlers {

class CPioneerRole : public ISelectableSettlerRole {
public:
    /* 0x450DA0 (thiscall, no arguments; ret 0; returns this): the constructor. ISelectableSettlerRole::Construct (0x452C70),
       the byte +0x40 from the frame (see BUGS.md row 138; stored as 0 here), a list sentinel of 0x20 bytes at +0x44, the
       dwords +0x30 and +0x34 = -1, +0x38, +0x3C, +0x48 and +0x18 = 0, the vtable 0x5C7CB0. */
    CPioneerRole *Construct();

    /* 0x450F80 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor (the save load).
       ISelectableSettlerRole::Load (0x452CC0) first, the byte +0x40 from the stale stream slot (BUGS.md row 140), the list
       sentinel at +0x44, the dword +0x48 = 0, the vtable 0x5C7CB0, the version 1 check (settler exception), the ints +0x30
       to +0x3C, the entries via ReadEntityObject and PushBackEntity (ISettlerRole.hpp; +0x48 counts them), byteC.
       The EH cleanup frame of the original (0x5B35E3) is not rebuilt. */
    CPioneerRole &Load(msvc6::IStream &stream);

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
    uint8_t  byte40;     /* +0x40: copied from an unwritten frame byte by the constructor (BUGS.md row 138); 0 */
    void    *list44;     /* +0x44: the list sentinel of the constructor (game_new(0x20), the element points to itself) */
    int      dword48;    /* +0x48: zero from the constructor */
};

static_assert(offsetof(CPioneerRole, dword30) == 0x30, "dword30");
static_assert(offsetof(CPioneerRole, dword3C) == 0x3C, "dword3C");
static_assert(offsetof(CPioneerRole, byte40) == 0x40, "byte40");
static_assert(offsetof(CPioneerRole, list44) == 0x44, "list44");
static_assert(offsetof(CPioneerRole, dword48) == 0x48, "dword48");

}
}
}

/* the hook entries (thiscall) */
game::roles::settlers::CPioneerRole *CC_THISCALL S4R_CPioneerRole_Construct(game::roles::settlers::CPioneerRole *self);
void *CC_THISCALL S4R_CPioneerRole_Load(game::roles::settlers::CPioneerRole *self, void *stream);
void CC_THISCALL S4R_CPioneerRole_LogicUpdate(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler);
void CC_THISCALL S4R_CPioneerRole_HandleEvent(game::roles::settlers::CPioneerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);

#endif

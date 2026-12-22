/* game/simulation/PileRoleOwner.hpp - the pile role with its owned flag, the pair the pile creation (CPileManager::Create, 0x41B1D0)
   passes around: the byte is nonzero when the role object belongs to the pile that is being made. The name and the layout
   are a guess from the code of 0x41B1D0 and 0x41BA20 (no RTTI): the copy moves the flag and the role to the new pair and
   clears the flag of the source, so the source no longer frees the role. */
#ifndef S4R_PILEROLEOWNER_HPP
#define S4R_PILEROLEOWNER_HPP

#include "msvc6.h"

/* PileRoleOwner.cpp */

namespace game {
namespace roles {
class IPileRole;
}
}

namespace game::simulation {

class PileRoleOwner {
public:
    /* 0x41BA20 (thiscall, one argument: the source pair; ret 4): the transfer copy of the original. The owned flag and the role
       of src are copied to this, the flag of src is cleared (the role stays in src too, as the original). Returns this (eax). */
    PileRoleOwner *MoveFrom(PileRoleOwner *src);

    /* +0x00: nonzero when the role belongs to this pair (freed through the role's slot 19 when the owner gives up) */
    uint8_t owned;
    /* +0x04: the pile role object (IPileRole) */
    game::roles::IPileRole *role;
};

static_assert(offsetof(PileRoleOwner, owned) == 0x00, "owned");
static_assert(offsetof(PileRoleOwner, role) == 0x04, "role");
static_assert(sizeof(PileRoleOwner) == 8, "PileRoleOwner is the 8-byte pair of the original");

}

/* the hook entry (thiscall, one stack argument) */
game::simulation::PileRoleOwner *CC_THISCALL S4R_PileRoleOwner_MoveFrom(game::simulation::PileRoleOwner *self,
                                                                       game::simulation::PileRoleOwner *src);

#endif

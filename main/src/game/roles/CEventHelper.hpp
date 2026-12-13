/* game/roles/CEventHelper.hpp - the settler roles' helper for an event that a ferry ship or the role's target object can take
   (a guess: no RTTI class of its own; the helper is a method of the settler role family, called from several roles). */
#ifndef S4R_CEVENTHELPER_HPP
#define S4R_CEVENTHELPER_HPP

#include "msvc6.h"

namespace game {
namespace simulation {
class ObjectBase;
}
namespace roles {

class ISettlerRole;
struct RoleEvent;

class CEventHelper {
public:
    /* 0x452E80 (thiscall: the role in ecx, the settler and the event as arguments; ret 8). Returns true when the event is
       taken. The event's flags (+0x14) give x (high word) and y (low word) of a ferry search (CFerrySearch::Find). When a
       ferry is found whose owner (byte +0x20 >> 4) is the settler's owner and the ferry's 0x466840 check takes it, the
       event is taken. Otherwise the role's target object (word +0x20 of the role) is cast to the ferry ship type; when that
       works, its virtual slots 31 (0x7C) and 16 (0x40) get the settler's id. The result is then false. */
    static bool Take(ISettlerRole *self, game::simulation::ObjectBase *settler, RoleEvent *ev);
};

}
}

/* the hook entry (thiscall; ret 8) */
bool CC_THISCALL S4R_CEventHelper_Take(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev);

#endif

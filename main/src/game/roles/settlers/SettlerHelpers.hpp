/* game/roles/settlers/SettlerHelpers.hpp - the helper calls that the settler roles share (CPioneerRole, CPriestRole). */
#ifndef S4R_ROLES_SETTLERS_SETTLERHELPERS_HPP
#define S4R_ROLES_SETTLERS_SETTLERHELPERS_HPP

#include "msvc6.h"
#include "game/ai/CAIMain.hpp"

namespace game {
namespace roles {
namespace settlers {

/* the event (code, player, id, value) to the AI manager's slot 11 (0x50B0F0; the object at 0x65F01C) */
inline void NotifyGui(int code, int player, int id, int value)
{
    game::ai::CAIMain::Current()->Event(code, player, id, value);
}

}
}
}

#endif

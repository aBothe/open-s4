/* game/script/SLuaHolder.hpp - SLuaHolder */
#ifndef S4R_GAME_SCRIPT_SLUAHOLDER_HPP
#define S4R_GAME_SCRIPT_SLUAHOLDER_HPP

#include "msvc6.h"

namespace game::script {

/* the Lua state the script manager works with (a pointer to a holder of the lua_State, as the original keeps it) */
struct SLuaHolder {
    void *L;
};

} /* namespace game::script */

#endif

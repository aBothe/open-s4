/* game/script/SScriptRefs.hpp - SScriptRefs */
#ifndef S4R_GAME_SCRIPT_SSCRIPTREFS_HPP
#define S4R_GAME_SCRIPT_SSCRIPTREFS_HPP

#include "msvc6.h"
#include "game/script/SLuaHolder.hpp"

namespace game::script {

/* the references of the script's functions in the Lua registry (this + 0x10): the state and one reference per
   function the game's scripts defined */
struct SScriptRefs {
    int         pad0;
    SLuaHolder *state; /* +0x04 */
    int         pad8;
    int         ref[256]; /* +0x0C: Lua references of the script functions, by id */
};

} /* namespace game::script */

#endif

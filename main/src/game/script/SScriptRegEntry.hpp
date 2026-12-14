/* game/script/SScriptRegEntry.hpp - one {name, function} entry of a registration table */
#ifndef S4R_GAME_SCRIPT_SSCRIPTREGENTRY_HPP
#define S4R_GAME_SCRIPT_SSCRIPTREGENTRY_HPP

#include "msvc6.h"

namespace game::script {

struct SScriptRegEntry {
    const char *name;
    void       *fn;
};

} /* namespace game::script */

#endif

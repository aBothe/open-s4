/* game/script/SScriptRegEntry.hpp - one {name, function} entry of a registration table */
#pragma once


namespace game::script {

struct SScriptRegEntry {
    const char *name;
    void       *fn;
};

} /* namespace game::script */

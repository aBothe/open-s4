/* game/persistence/BadClassID.hpp - CPersistence::BadClassID, the persistence bad-class-ID error (RTTI
 * .?AVBadClassID@CPersistence@@, vtable 0x5C1F84). The original nests it in CPersistence; it has its own header here, as the
 * task asks for one header per type. Slot 0 of its vtable is the message function (0x408980; the name What is a guess). */
#ifndef S4R_GAME_PERSISTENCE_BADCLASSID_HPP
#define S4R_GAME_PERSISTENCE_BADCLASSID_HPP

#include "msvc6.h"

namespace game::persistence {

struct BadClassID {
    /* 0x408980 (vtable slot 0 of 0x5C1F84; thiscall, no stack argument, ret; returns the message 'persistence bad class ID'
     * at 0x626858). The object is not read. */
    const char *What();
};

}

/* 0x408980 (the thunk of What for the hook; thiscall, no stack argument, ret) */
const char *CC_THISCALL S4R_BadClassID_What(game::persistence::BadClassID *self);

#endif

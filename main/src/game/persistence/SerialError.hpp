/* game/persistence/SerialError.hpp - CPersistence::SerialError, the persistence (de)-serialisation error (RTTI
 * .?AVSerialError@CPersistence@@, vtable 0x5C1F8C). The original nests it in CPersistence; it has its own header here, as the
 * task asks for one header per type. Slot 0 of its vtable is the message function (0x408970; the name What is a guess). */
#ifndef S4R_GAME_PERSISTENCE_SERIALERROR_HPP
#define S4R_GAME_PERSISTENCE_SERIALERROR_HPP

#include "msvc6.h"

namespace game::persistence {

struct SerialError {
    /* 0x408970 (vtable slot 0 of 0x5C1F8C; thiscall, no stack argument, ret; returns the message 'persistence
     * (de)-serialisation error' at 0x626830). The object is not read. */
    const char *What();
};

}

/* 0x408970 (the thunk of What for the hook; thiscall, no stack argument, ret) */
const char *CC_THISCALL S4R_SerialError_What(game::persistence::SerialError *self);

#endif

/* game/persistence/SerialError.hpp - CPersistence::SerialError, the persistence (de)-serialisation error (RTTI
 * .?AVSerialError@CPersistence@@). The original nests it in CPersistence; it has its own header here, as the task asks for one
 * header per type. */
#ifndef S4R_GAME_PERSISTENCE_SERIALERROR_HPP
#define S4R_GAME_PERSISTENCE_SERIALERROR_HPP

#include "game/persistence/Error.hpp"

namespace game::persistence {

class SerialError final : public Error {
public:
    /* 0x408970 (virtual slot 0; thiscall, no stack argument, ret; returns the message
     * 'persistence (de)-serialisation error' at 0x626830). The object is not read. */
    const char *What() override;

    /* throws a new object with the game's throw info 0x60C8F8 (on a failed stream); does not return (not declared so: the callers
     * keep their ret) */
    static void Throw();
};

}

/* 0x408970 (the thunk of What for the hook; thiscall, no stack argument, ret) */
const char *CC_THISCALL S4R_SerialError_What(game::persistence::SerialError *self);

#endif

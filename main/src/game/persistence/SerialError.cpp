/**
 * @file SerialError.cpp
 * @brief game::persistence::SerialError: the message and the throw of the persistence (de)-serialisation error.
 */
#include "game/persistence/SerialError.hpp"

/* the message string in the game's data */
static inline const char * SerialErrorMessage() { return "persistence (de)-serialisation error"; }

namespace game::persistence {

void SerialError::Throw()
{
    SerialError error;
    msvc6::CxxThrowException(&error, reinterpret_cast<const void *>(0x0060C8F8u));
}

const char *SerialError::What()
{
    return SerialErrorMessage();
}

}

const char *CC_THISCALL S4R_SerialError_What(game::persistence::SerialError *self)
{
    const char *r = self->SerialError::What();
    S4R_NO_TAIL_JUMP();
    return r;
}

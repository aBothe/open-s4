/**
 * @file BadClassID.cpp
 * @brief game::persistence::BadClassID: the message and the throw of the persistence bad-class-ID error.
 */
#include "game/persistence/BadClassID.hpp"

/* the message string in the game's data */
static const char *BadClassIdMessage() { return "persistence bad class ID"; }

namespace game::persistence {

void BadClassID::Throw()
{
    BadClassID error;
    msvc6::CxxThrowException(&error, reinterpret_cast<const void *>(0x0060C8E8u));
}

const char *BadClassID::What()
{
    return BadClassIdMessage();
}

}

const char *CC_THISCALL S4R_BadClassID_What(game::persistence::BadClassID *self)
{
    const char *r = self->BadClassID::What();
    S4R_NO_TAIL_JUMP();
    return r;
}

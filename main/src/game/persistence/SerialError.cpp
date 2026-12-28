/**
 * @file SerialError.cpp
 * @brief game::persistence::SerialError: the message of the (de)-serialisation error (vtable 0x5C1F8C, slot 0).
 */

/*
 * SerialError.cpp - the message slot 0x408970: mov eax, 0x626830 (the string literal); ret. No stack argument and no read of
 * the object.
 */
#include "engine/ExeImage.hpp"
#include "game/persistence/SerialError.hpp"

/* the message string in the game's data */
static inline const char * SerialErrorMessage() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00626830)); }

namespace game::persistence {

const char *SerialError::What()
{
    return SerialErrorMessage();
}

}

const char *CC_THISCALL S4R_SerialError_What(game::persistence::SerialError *self)
{
    const char *r = self->What();
    S4R_NO_TAIL_JUMP();
    return r;
}

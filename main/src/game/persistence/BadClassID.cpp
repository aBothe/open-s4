/**
 * @file BadClassID.cpp
 * @brief game::persistence::BadClassID: the message of the bad-class-ID error (vtable 0x5C1F84, slot 0).
 */

/*
 * BadClassID.cpp - the message slot 0x408980: mov eax, 0x626858 (the string literal); ret. No stack argument and no read of
 * the object.
 */
#include "engine/ExeImage.hpp"
#include "game/persistence/BadClassID.hpp"

/* the message string in the game's data */
static const char *BadClassIdMessage() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x00626858)); }

namespace game::persistence {

const char *BadClassID::What()
{
    return BadClassIdMessage();
}

}

const char *CC_THISCALL S4R_BadClassID_What(game::persistence::BadClassID *self)
{
    const char *r = self->What();
    S4R_NO_TAIL_JUMP();
    return r;
}

/* game/persistence/Error.hpp - CPersistence::Error, the base of the persistence errors (RTTI .?AVError@CPersistence@@): one
 * virtual slot, pure in the original, and no destructor. It is not declared pure here, because the original's copy
 * constructor (0x4089A0) builds a plain Error: the slot ends the program as a pure call does. */
#ifndef S4R_GAME_PERSISTENCE_ERROR_HPP
#define S4R_GAME_PERSISTENCE_ERROR_HPP

#include "msvc6.h"
#include "msvc6_crt.h"

namespace game::persistence {

class Error {
public:
    /* virtual slot 0: the message (the name is a guess) */
    virtual const char *What()
    {
        game_purecall();
        return nullptr;
    }
};

static_assert(sizeof(Error) == 4, "CPersistence::Error is its vptr only");

}

#endif

/* game/persistence/EntityLoad.hpp - the bad-version exit of the entity load constructors (CBuilding, CPile). The original throws its
   invalid-map exception with _CxxThrowException (0x5B0280); the EH frame of the original is not reproduced, as in the other
   constructors. */
#ifndef S4R_GAME_ENTITYLOAD_HPP
#define S4R_GAME_ENTITYLOAD_HPP

#include "CS4InvalidMapException.hpp"
#include "game/EntityConstants.hpp"

namespace game::persistence {

/* the invalid-map exception (0x5B0280, throw info 0x60C650): the version of an entity
   record is not 1. Never returns. */
__attribute__((noinline)) inline void ThrowInvalidEntityVersion()
{
    CS4InvalidMapException::Throw();
    for (;;) {
    } /* not reached: _CxxThrowException does not return */
}

}

#endif

/* game/persistence/EntityLoad.hpp - the bad-version exit of the entity load constructors (CBuilding, CPile). The original throws its
   invalid-map exception with _CxxThrowException (0x5B0280); the EH frame of the original is not reproduced, as in the other
   constructors. */
#ifndef S4R_GAME_ENTITYLOAD_HPP
#define S4R_GAME_ENTITYLOAD_HPP

#include "msvc6.h"
#include "game/EntityConstants.hpp"

namespace game::persistence {

/* 0x5B0280 with the invalid-map exception object (vtable 0x5C1B88) and its throw info (0x60C650): the version of an entity
   record is not 1. Never returns. */
__attribute__((noinline)) inline void ThrowInvalidEntityVersion()
{
    void *exception = INVALID_MAP_EXCEPTION_VTBL;
    CXX_THROW_CALL(&exception, engine::bbsupport::CBBException::ThrowInfo());
    for (;;) {
    } /* not reached: _CxxThrowException does not return */
}

}

#endif

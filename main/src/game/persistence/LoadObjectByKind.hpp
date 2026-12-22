/* game/persistence/LoadObjectByKind.hpp - 0x41B4D0 (cdecl, two arguments: the input stream, then the kind; ret 0): the load of an object of a
   given kind. The kind (unsigned, compared as unsigned) selects one of six cases: each reads the object with the persistence reader
   (S4R_PersistenceRegistry_ReadObject, 0x4088D0) and returns the reader's result cast by __RTDynamicCast (0x5B03B0) from the base type
   descriptor 0x626890 to the case's type descriptor (kind 0: 0x6279C8, 1: 0x627730, 2: 0x6279F0, 3: 0x6276E0, 4: 0x627AB0,
   5: 0x627708); the cast is called with (object, 0, base, target, 1). A kind above 5 throws an exception object with the vtable
   0x5C1B88 (the helper 0x404200 writes it) through _CxxThrowException (0x5B0280, stdcall, throw info 0x60C650); it does not return.
   Names are guesses from the use. */
#pragma once

#include "msvc6.h"

namespace game::persistence {

void *LoadObjectByKind(void *stream, uint32_t kind);

}

void *CC_CDECL S4R_LoadObjectByKind(void *stream, uint32_t kind);

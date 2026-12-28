/*
 * MapAccessMemory.hpp - operator new and operator delete of MapAccess.dll (image base 0x19C00000), called through the DLL's own
 * import slots. 0x19C06366 jumps through 0x19C07100 (MSVCRT ??2@YAPAXI@Z) and 0x19C06360 through 0x19C07104 (MSVCRT ??3@YAXPAX@Z).
 * Helpers only: no types in this header.
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPACCESSMEMORY_HPP
#define S4R_ENGINE_MAPACCESS_MAPACCESSMEMORY_HPP

#include "msvc6.h"

namespace engine {
namespace mapaccess {

/* 0x19C07100: MSVCRT ??2@YAPAXI@Z (operator new) */
const uintptr_t kIatOperatorNew = 0x19C07100;
/* 0x19C07104: MSVCRT ??3@YAXPAX@Z (operator delete) */
const uintptr_t kIatOperatorDelete = 0x19C07104;

typedef void *(CC_CDECL *OperatorNewFunction)(unsigned size);
typedef void(CC_CDECL *OperatorDeleteFunction)(void *block);

/* 0x19C06366: operator new of the DLL */
inline void *AllocateOperatorNew(unsigned size)
{
    return ((OperatorNewFunction)IAT_PTR(kIatOperatorNew))(size);
}

/* 0x19C06360: operator delete of the DLL (the block may be null, as in the original) */
inline void FreeOperatorDelete(void *block)
{
    ((OperatorDeleteFunction)IAT_PTR(kIatOperatorDelete))(block);
}

} /* namespace mapaccess */
} /* namespace engine */

#endif

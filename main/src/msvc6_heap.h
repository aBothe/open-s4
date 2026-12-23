/* msvc6_heap.h - the game's heap: operator new and operator delete of S4_Main.exe (thunks into MSVCRT).
 * Nothing from the game is included here, so that generic code (the VC6 containers, util/GameHeap.hpp) can allocate
 * without s4.h. runtime.cpp routes C++ new/delete to these. */
#ifndef S4R_MSVC6_HEAP_H
#define S4R_MSVC6_HEAP_H

#include <stddef.h>

#include "msvc6.h"

#define game_new       ((void *(CC_CDECL *)(size_t))0x005B0242)
#define game_delete    ((void (CC_CDECL *)(void *))0x005AFEF6)

#endif

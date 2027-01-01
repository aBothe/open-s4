/* msvc6_heap.h - the game's heap: operator new and operator delete of S4_Main.exe (thunks into MSVCRT).
 * Nothing from the game is included here, so that generic code (the VC6 containers, util/GameHeap.hpp) can allocate
 * without anything of the game. runtime.cpp routes C++ new/delete to these. */
#pragma once

#include <stddef.h>

#include "msvc6.h"

#define game_new       msvc6::OperatorNew
#define game_delete    msvc6::OperatorDelete

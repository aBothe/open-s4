/* game/ReadCurrentGameMapFile.hpp - 0x4E6560 (ReadCurrentGameMapFile.cpp): cdecl, no arguments, ret 0; returns true (al = 1).
 * The name is a guess: it loads the map file at the size of the running game and discards the result. */
#pragma once

#include "msvc6.h"

namespace game {

/* 0x4E6560 (cdecl, no arguments; ret 0; returns true): a CMapFile on the stack, LoadMapFile(file, the map size of the
 * CStateGame), Close, Destruct. The return value of LoadMapFile is not read. */
bool CC_CDECL S4R_ReadCurrentGameMapFile_4E6560();

}

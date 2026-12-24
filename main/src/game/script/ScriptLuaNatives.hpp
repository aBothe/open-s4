/* game/script/ScriptLuaNatives.hpp - Lua C functions of the script code (ScriptLuaNatives.cpp): cdecl, no arguments;
   each reads its Lua arguments itself and returns the eax the original leaves (the Lua core reads it). */
#ifndef S4R_GAME_SCRIPT_SCRIPTLUANATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTLUANATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x4806D0 (cdecl, plain ret): one Lua argument, the key; pushes the value of the first of the six 24-byte entries at 0x794110
   whose key (int at +0) equals it, else 0. Name guessed from the registration. */
int CC_CDECL S4R_LuaTableValueByKey(void);

/* 0x481640 (cdecl, plain ret): two Lua arguments x and y; pushes the byte at +0x21 of the object in the cell (y * W + x) of the
   cell word table 0x681E08, when that object has kind 2 or 4 and its packed position matches; else -1. */
int CC_CDECL S4R_LuaCellObjectByte21(void);

/* 0x4819B0 (cdecl, plain ret): one Lua argument; stores 1 at 0x628594 when it is not 0, else 0. Registered as "db". */
int CC_CDECL S4R_LuaSetDebugFlag(void);

/* 0x481E90 (cdecl, plain ret): one Lua argument, a string; when it is not empty it goes to OutputDebugStringA (IAT 0x5C138C),
   then the text at 0x64EC4C. */
int CC_CDECL S4R_LuaDebugOutput(void);

}

#endif

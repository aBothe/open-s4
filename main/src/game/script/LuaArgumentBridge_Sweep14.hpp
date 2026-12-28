/* LuaArgumentBridge_Sweep14.hpp - hook entries of the two naked Lua bridge functions (see LuaArgumentBridge_Sweep14.cpp). Global
 * scope, no namespace: neither function belongs to a class. */
#ifndef S4R_LUAARGUMENTBRIDGE_SWEEP14_HPP
#define S4R_LUAARGUMENTBRIDGE_SWEEP14_HPP

#include "msvc6.h"

extern "C" {
/* 0x47F630 (cdecl, one stack argument; plain ret; naked) */
void CC_CDECL S4R_LuaPushArguments47F630(void);
/* 0x47F720 (cdecl, two stack arguments; plain ret; naked) */
void CC_CDECL S4R_LuaReadResults47F720(void);
}

#endif

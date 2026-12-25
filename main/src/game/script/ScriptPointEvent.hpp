/* game/script/ScriptPointEvent.hpp - the Lua command at 0x481BE0 (cdecl, no arguments; ret 0; the arguments are read from the Lua
 * stack). The name is a guess from the use: it sends the event 0xFA (vtable slot 8) to every object with a flag nibble that stands
 * on the ring of a point. */
#ifndef S4R_GAME_SCRIPT_SCRIPTPOINTEVENT_HPP
#define S4R_GAME_SCRIPT_SCRIPTPOINTEVENT_HPP

#include "msvc6.h"

namespace game::script {

/* 0x481BE0 (cdecl, no arguments; ret 0): two numbers x and y from the Lua stack (ReadIntArgument, arguments 1 and 2) */
void CC_CDECL ScriptPointEvent_481BE0();

}

#endif

/* game/script/ScriptEventNatives.hpp - two small event senders of S4_Main.exe (ScriptEventNatives.cpp). Both are cdecl with plain ret and
   send one CEvn_Event to the event engine (0xA32A10). */
#ifndef S4R_GAME_SCRIPT_SCRIPTEVENTNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTEVENTNATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x481CF0 (cdecl, no arguments; plain ret): sends the event 0x6C (wParam 0, lParam 0) to the event engine, when there is one.
   The owner of the function is not known (a guess: a free function); it is called from no rebuilt code. */
void CC_CDECL S4R_SendEvent6C(void);

/* 0x481D70 (cdecl, plain ret; a Lua C function): the integer argument 1 of the script call; when it is 1..0x90 (signed compare),
   the event 0xB with that number as wParam is sent to the event engine. The name is a guess from the use. */
void CC_CDECL S4R_LuaSendEvent11(void);

}

#endif

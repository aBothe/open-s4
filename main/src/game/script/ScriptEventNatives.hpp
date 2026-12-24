/* game/script/ScriptEventNatives.hpp - small event senders of S4_Main.exe (ScriptEventNatives.cpp). All are cdecl with plain ret and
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

/* 0x486AE0 (cdecl, no arguments; plain ret): sends the event 0x37 with wParam 1 and lParam 0, when the event engine exists. The
   name is from the event; the owner is not known. */
void CC_CDECL S4R_SendEvent37(void);

/* 0x486B60 (cdecl, no arguments; plain ret): sends the event 0x17 (wParam 0, lParam 0), when the event engine exists. */
void CC_CDECL S4R_SendEvent17(void);

/* 0x486D00 (cdecl, no arguments; plain ret): sends the event 0x26E with wParam 0x10001 and lParam 0, without a null test (as the
   original does: a missing engine crashes in both). */
void CC_CDECL S4R_SendEvent26E(void);

/* 0x4871E0 (cdecl, plain ret; a Lua C function): the integer argument 1 of the script call; when it is 1..0x63 (signed compare),
   the event 0x12 with that number as lParam is sent (wParam 0). The event engine is not null-tested, as in the original. */
void CC_CDECL S4R_LuaSendEvent12(void);

}

#endif

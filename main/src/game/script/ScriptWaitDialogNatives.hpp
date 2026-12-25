/* game/script/ScriptWaitDialogNatives.hpp - the Lua native that opens the wait dialog with a countdown (ScriptWaitDialogNatives.cpp). */
#ifndef S4R_GAME_SCRIPT_SCRIPTWAITDIALOGNATIVES_HPP
#define S4R_GAME_SCRIPT_SCRIPTWAITDIALOGNATIVES_HPP

#include "msvc6.h"

namespace game::script {

/* 0x4849F0 (cdecl, no arguments; plain ret; Lua C function; the original has an SEH frame whose only cleanup is the trivial
   destructor of the stack CEvn_Event, so the frame is not reproduced): argument 1 (ReadIntArgument) is the countdown in seconds.
   The event 0x273 (kWaitOpen) is sent with wParam 0 and lParam 0 (no null test: a missing engine crashes in both), then the
   countdown is set by 0x55C970. The name is a guess from the event. */
void CC_CDECL S4R_LuaOpenWaitDialog(void);

}

#endif

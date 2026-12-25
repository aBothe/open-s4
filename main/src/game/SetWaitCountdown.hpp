/* game/SetWaitCountdown.hpp - the setter of the wait dialog's countdown (0x55C970, SetWaitCountdown.cpp). It is called by the
 * Lua native that opens the wait dialog (ScriptWaitDialogNatives.cpp) and by the menu key handler (GuiRefreshMenuMessage.cpp). */
#ifndef S4R_GAME_SETWAITCOUNTDOWN_HPP
#define S4R_GAME_SETWAITCOUNTDOWN_HPP

#include "msvc6.h"

/* 0x55C970 (cdecl, one stack argument: the countdown in seconds; ret 0): stores the value at 0xA18228, the flag (value != 0) at
 * 0xA18224 and the same flag at +0x52 of the handler at 0xA32A30 (CGuiEventHandler::pad52). */
void CC_CDECL S4R_SetWaitCountdown(int32_t seconds);

#endif

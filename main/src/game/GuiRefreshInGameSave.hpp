/* game/GuiRefreshInGameSave.hpp - GUI refresh of the in-game save dialog 0x21 (see GuiRefreshInGameSave.cpp). A free function. */
#ifndef S4R_GUIREFRESHINGAMESAVE_HPP
#define S4R_GUIREFRESHINGAMESAVE_HPP

#include "msvc6.h"

/* 0x55E690 (cdecl, no arguments; ret 0): nothing when the GUI engine (0xA32A0C) does not exist, otherwise the body 0x55E6A0.
   0x55E6A0 (cdecl, no arguments; ret 0): nothing when the text manager (0xA32A3C) does not exist. Otherwise control 0x39F of dialog 0x21
   is hidden, the name label 0x392 gets the empty text, and, outside a network game, the chosen save name is cleared. Then the OK button
   0x390 is disabled, control 0x391 is hidden, the save list scroll (0xA18258) is reset to 0, the edit properties of 0x392 are set (0x10, 4),
   and the ten rows are refreshed (S4R_RefreshInGameSaveRows, 0x55E5C0). In a network game the name label 0x392 is disabled and gets the
   chosen save name, the OK button is enabled unless the game type's flag 67 is set (and a game type exists), and the ten row controls of
   the table at 0x601D98 are enabled. */
void CC_CDECL S4R_RefreshInGameSaveDialog(void);
void CC_CDECL S4R_RefreshInGameSaveDialogBody(void);
/* 0x55E880 (cdecl; msg, wParam, lParam; returns false only without the event engine): the message procedure of dialog 0x21
   (CGuiEventHandler_InGameSave.cpp). It is opened by CGuiEventHandler::ReplacePanel for panel key 5. */
bool CC_CDECL S4R_InGameSaveDialog_MessageProc(int msg, int wParam, int lParam);

#endif

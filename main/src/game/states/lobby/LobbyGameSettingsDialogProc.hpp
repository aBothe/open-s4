/* game/states/lobby/LobbyGameSettingsDialogProc.hpp - the message procedure of the network game settings dialog (0x53A540,
 * see LobbyGameSettingsDialogProc.cpp). CStateLobbyGameSettings::OpenDialog opens it. */
#ifndef S4R_GAME_STATES_LOBBY_LOBBYGAMESETTINGSDIALOGPROC_HPP
#define S4R_GAME_STATES_LOBBY_LOBBYGAMESETTINGSDIALOGPROC_HPP

#include "msvc6.h"

/* 0x53A540 (GuiDialogProc, cdecl, three arguments: msg, wParam, lParam; ret; returns al): false only without the event engine
   (0xA32A10), otherwise true. */
bool CC_CDECL S4R_LobbyGameSettingsDialogProc(int msg, int wParam, int lParam);

#endif

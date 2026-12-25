/* game/PanelDialog24MessageProc.hpp - the message procedure of the panel dialog 0x24 (see PanelDialog24MessageProc.cpp). */
#ifndef S4R_GAME_PANELDIALOG24MESSAGEPROC_HPP
#define S4R_GAME_PANELDIALOG24MESSAGEPROC_HPP

#include "msvc6.h"

/* 0x565330 (GuiDialogProc of the panel dialog 0x24, cdecl, three arguments: msg, wParam, lParam; ret; returns al): false without
   the event engine, otherwise true. */
bool CC_CDECL S4R_PanelDialog24MessageProc(int msg, int wParam, int lParam);

#endif

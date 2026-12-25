/* game/SoundDialog25MessageProc.hpp - the message procedure of the sound dialog 0x25 (see SoundDialog25MessageProc.cpp). */
#ifndef S4R_GAME_SOUNDDIALOG25MESSAGEPROC_HPP
#define S4R_GAME_SOUNDDIALOG25MESSAGEPROC_HPP

#include "msvc6.h"

/* 0x566BA0 (GuiDialogProc of the sound dialog 0x25, cdecl, three arguments: msg, wParam, lParam; ret; returns al): false without
   the event engine, otherwise true. */
bool CC_CDECL S4R_SoundDialog25MessageProc(int msg, int wParam, int lParam);

#endif

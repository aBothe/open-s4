/* game/VehicleBarDialogProc.hpp - the message procedure of the vehicle bar dialog 0x33 (see VehicleBarDialogProc.cpp). */
#ifndef S4R_GAME_VEHICLEBARDIALOGPROC_HPP
#define S4R_GAME_VEHICLEBARDIALOGPROC_HPP

#include "msvc6.h"

/* 0x54D7A0 (GuiDialogProc of the vehicle bar dialog 0x33, cdecl, three arguments: msg, wParam, lParam; ret; returns al): false
   without the event engine, otherwise true. */
bool CC_CDECL S4R_VehicleBarDialogProc(int msg, int wParam, int lParam);

#endif

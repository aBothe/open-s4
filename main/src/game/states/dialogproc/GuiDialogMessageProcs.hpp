/* game/states/dialogproc/GuiDialogMessageProcs.hpp - the message procedures of three GUI dialogs (see GuiDialogMessageProcs.cpp).
 * All are cdecl GuiDialogProc callbacks: bool(int msg, int wParam, int lParam). */
#pragma once

#include "msvc6.h"

bool CC_CDECL S4R_BasicOccupation_MessageProc(int msg, int wParam, int lParam);        /* 0x55D200: dialog 0x20 (panel 31) */
bool CC_CDECL S4R_Camera_MessageProc(int msg, int wParam, int lParam);  /* 0x55F340: dialog 0x02 (camera window) */
bool CC_CDECL S4R_WarMachine_MessageProc(int msg, int wParam, int lParam);        /* 0x52F2A0: dialog 0x28 (panel 20) */

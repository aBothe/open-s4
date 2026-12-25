/* game/states/GuiDialogMessageProcs.hpp - the message procedures of three GUI dialogs (see GuiDialogMessageProcs.cpp).
 * All are cdecl GuiDialogProc callbacks: bool(int msg, int wParam, int lParam). */
#ifndef S4R_GUIDIALOGMESSAGEPROCS_HPP
#define S4R_GUIDIALOGMESSAGEPROCS_HPP

#include "msvc6.h"

bool CC_CDECL S4R_Dialog20_MessageProc(int msg, int wParam, int lParam);        /* 0x55D200: dialog 0x20 (panel 31) */
bool CC_CDECL S4R_Dialog02_CameraMessageProc(int msg, int wParam, int lParam);  /* 0x55F340: dialog 0x02 (camera window) */
bool CC_CDECL S4R_Dialog28_MessageProc(int msg, int wParam, int lParam);        /* 0x52F2A0: dialog 0x28 (panel 20) */

#endif

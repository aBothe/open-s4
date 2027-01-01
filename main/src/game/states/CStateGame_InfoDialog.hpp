/* CStateGame_InfoDialog.hpp - functions of CStateGame_InfoDialog.cpp */
#pragma once

#include "msvc6.h"
#include "engine/IGuiEngine.hpp"

/* the message procedure 0x53EF70 and its texts 0x53EF00 */
bool CC_CDECL S4R_InGameInfoDialog(int msg, int wParam, int lParam); /* 0x53EF70: dialog 0x14 */
void  CC_CDECL    S4R_InGameInfoDialog_UpdateTexts();
/* the same procedure as the main menu's error dialog uses it */
#define MainScreenErrorDialogProc           ((GuiDialogProc)S4R_InGameInfoDialog)

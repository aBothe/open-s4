/* game/states/dialogproc/GraphicsMessageProc.hpp - the message procedure of the panel dialog 0x24 (see GraphicsMessageProc.cpp). */
#pragma once

#include "msvc6.h"

/* 0x565330 (GuiDialogProc of the panel dialog 0x24, cdecl, three arguments: msg, wParam, lParam; ret; returns al): false without
   the event engine, otherwise true. */
bool CC_CDECL S4R_Graphics_MessageProc(int msg, int wParam, int lParam);

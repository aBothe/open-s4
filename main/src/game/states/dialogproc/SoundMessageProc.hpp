/* game/states/dialogproc/SoundMessageProc.hpp - the message procedure of the sound dialog 0x25 (see SoundMessageProc.cpp). */
#pragma once

#include "msvc6.h"

/* 0x566BA0 (GuiDialogProc of the sound dialog 0x25, cdecl, three arguments: msg, wParam, lParam; ret; returns al): false without
   the event engine, otherwise true. */
bool CC_CDECL S4R_Sound_MessageProc(int msg, int wParam, int lParam);

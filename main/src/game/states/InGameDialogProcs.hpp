/* game/states/InGameDialogProcs.hpp - the message procedures of the in-game dialogs 3..7 (the dialogs that InGameDialog0MessageProc
 * opens with the controls 0x25E..0x262). Each is cdecl: msg, wParam, lParam; returns false only without the event engine. The
 * bodies are in the files named after each procedure in game/states. */
#ifndef S4R_GAME_STATES_INGAMEDIALOGPROCS_HPP
#define S4R_GAME_STATES_INGAMEDIALOGPROCS_HPP

#include "msvc6.h"

/* 0x56DB80 (dialog 3): the tabs 0x218..0x21C (game/states/InGameDialog03MessageProc.cpp) */
bool CC_CDECL S4R_InGameDialog03_MessageProc(int msg, int wParam, int lParam);

/* 0x56E9E0 (dialog 4): the controls 0x2E9..0x2EC (game/states/InGameDialog04MessageProc.cpp) */
bool CC_CDECL S4R_InGameDialog04_MessageProc(int msg, int wParam, int lParam);

/* 0x5674E0 (dialog 0x1D): the controls 0x4D4..0x4E0 (game/states/InGameDialog1DMessageProc.cpp) */
bool CC_CDECL S4R_InGameDialog1D_MessageProc(int msg, int wParam, int lParam);

/* 0x56F860 (dialog 7): the controls 0x3FD..0x400 (game/states/InGameDialog07MessageProc.cpp) */
bool CC_CDECL S4R_InGameDialog07_MessageProc(int msg, int wParam, int lParam);

/* 0x56FD90 (dialog 5): the controls 0x42B..0x42D (game/states/InGameDialog05MessageProc.cpp) */
bool CC_CDECL S4R_InGameDialog05_MessageProc(int msg, int wParam, int lParam);

/* 0x570200 (dialog 6): the controls 0x618..0x61A (game/states/InGameDialog06MessageProc.cpp) */
bool CC_CDECL S4R_InGameDialog06_MessageProc(int msg, int wParam, int lParam);

#endif

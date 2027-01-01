/* game/states/dialogproc/InGameDialogProcs.hpp - the message procedures of the in-game dialogs 3..7 (the dialogs that MainMessageProc
 * opens with the controls 0x25E..0x262). Each is cdecl: msg, wParam, lParam; returns false only without the event engine. The
 * bodies are in the files named after each procedure in game/states. */
#pragma once

#include "msvc6.h"

/* 0x56DB80 (dialog 3): the tabs 0x218..0x21C (game/states/dialogproc/BuildTabMessageProc.cpp) */
bool CC_CDECL S4R_BuildTab_MessageProc(int msg, int wParam, int lParam);

/* 0x56E9E0 (dialog 4): the controls 0x2E9..0x2EC (game/states/dialogproc/SettlersTabMessageProc.cpp) */
bool CC_CDECL S4R_SettlersTab_MessageProc(int msg, int wParam, int lParam);

/* 0x5674E0 (dialog 0x1D): the controls 0x4D4..0x4E0 (game/states/dialogproc/FindSettlerMessageProc.cpp) */
bool CC_CDECL S4R_FindSettler_MessageProc(int msg, int wParam, int lParam);

/* 0x56F860 (dialog 7): the controls 0x3FD..0x400 (game/states/dialogproc/OptionsTabMessageProc.cpp) */
bool CC_CDECL S4R_OptionsTab_MessageProc(int msg, int wParam, int lParam);

/* 0x56FD90 (dialog 5): the controls 0x42B..0x42D (game/states/dialogproc/ProductionTabMessageProc.cpp) */
bool CC_CDECL S4R_ProductionTab_MessageProc(int msg, int wParam, int lParam);

/* 0x570200 (dialog 6): the controls 0x618..0x61A (game/states/dialogproc/StatisticsTabMessageProc.cpp) */
bool CC_CDECL S4R_StatisticsTab_MessageProc(int msg, int wParam, int lParam);

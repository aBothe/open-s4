/* ProblemReportDialog.hpp - the window procedure of the problem report dialog (0x4C7440). Free function: no class owns the dialog. */
#ifndef S4R_GAME_STATES_PROBLEMREPORTDIALOG_HPP
#define S4R_GAME_STATES_PROBLEMREPORTDIALOG_HPP

#include "msvc6.h"

/* 0x4C7440 (stdcall, four arguments, ret 0x10): the DialogBoxParamA procedure of dialog 0x79 (caller 0x4EA0E9). */
INT_PTR CC_STDCALL S4R_ProblemReportDialogProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

#endif /* S4R_GAME_STATES_PROBLEMREPORTDIALOG_HPP */

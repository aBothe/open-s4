/* LargeDialogProcs.hpp - dialog procedures of mainwindow_large.txt (stdcall, four arguments, ret 0x10, result in eax).
 * Those of 0x407220,
 * 0x407840 and 0x40FAC0 return 1 for WM_CLOSE, WM_INITDIALOG and every WM_COMMAND, else 0. */
#ifndef S4E_DIALOGS_LARGEDIALOGPROCS_HPP
#define S4E_DIALOGS_LARGEDIALOGPROCS_HPP

#include <windows.h>

namespace editor::dialogs {

/* 0x407220: dialog 265, the settings of a random map. LPARAM is the caller's RandomMapKeyParameters; OK writes it. */
INT_PTR WINAPI RandomMapDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x407840 (its cases go on up to 0x4085AC): dialog 269, the 8 configurable landscape object brushes. */
INT_PTR WINAPI LandscapeBrushDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x40FAC0: dialogs 129 and 270, the map settings. */
INT_PTR WINAPI MapSettingsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x406980: dialog 271, the minimap. Returns 0 for messages it does not handle. */
INT_PTR WINAPI MiniMapDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x40C9A0: dialog 117, the tool selection tree. Returns 0 for messages it does not handle. */
INT_PTR WINAPI ToolSelectionDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x40DB30: dialogs 144, 237, 238 and 268, the garrison of a building (LPARAM: its index). Returns 0 for messages it
 * does not handle. */
INT_PTR WINAPI GarrisonDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x40E7A0: dialog 127, the parties and constellations of the map (LPARAM: column and row of a map position). Returns 0
 * for messages it does not handle. */
INT_PTR WINAPI PartySettingsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x40CE20: dialog 128, the tool settings window. Returns 0 for messages it does not handle. */
INT_PTR WINAPI ToolSettingsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

} // namespace editor::dialogs

#endif

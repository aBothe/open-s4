/* MainWindowLargeFunctions.hpp - the functions of mainwindow_large.txt that are not dialog procedures (all cdecl). */
#ifndef S4E_MAINWINDOW_MAINWINDOWLARGEFUNCTIONS_HPP
#define S4E_MAINWINDOW_MAINWINDOWLARGEFUNCTIONS_HPP

#include <stdint.h>
#include <windows.h>

#include "mainwindow/RandomMapKeyParameters.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "mainwindow/UserSettingsBlock.hpp"

namespace editor::mainwindow {

/* 0x40D920 (cdecl, one argument; ret; no result used): writes the block to "S4Editor.uif" behind the dword 0x1DEC0027,
 * in the directory that the registry value names. */
void WriteUserSettingsFile(UserSettingsBlock *settings);

/* 0x4070A0 (cdecl, three arguments; ret): completes the record and shows its 8 digit key in the control. */
void ShowRandomMapKey(RandomMapKeyParameters *parameters, HWND dialog, int32_t controlId);


/* 0x40F830 (cdecl, four arguments; ret): shows the player slot (1 to 8) and the constellation (1 based) of the table in
 * the controls and the title of dialog 127. */
void ShowPartySettings(mapsupport::RandomMapSetup *setup, HWND dialog, int32_t slotNumber, int32_t constellationNumber);


/* 0x406DA0 (cdecl, one argument; ret): loads the names (0x4050E0, and the empty names of the table at 0x44F0C0), then
 * the block from "S4Editor.uif" or, without a valid file, the defaults; sets the block's directory to the current one. */
void LoadUserSettings(UserSettingsBlock *settings);

/* 0x406550 (stdcall, ret 0x10): the window procedure of the main window. */
LRESULT WINAPI MainWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

} // namespace editor::mainwindow

#endif

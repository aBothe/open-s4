/* ViewAndFileCommands.hpp - the WM_COMMAND cases of the map view's window procedure 0x4086C0 whose code lies from
 * 0x408FB0 to 0x40A2B0 (the listing shows it as the two pieces 0x408FB0 and 0x409A80). They are not functions of the
 * original: they use the procedure's frame and leave through its epilogue, so nothing is hooked here. The port of
 * 0x4086C0 calls HandleViewAndFileCommand. Free functions: the window procedure has no class. */
#pragma once

#include <stdint.h>
#include <windows.h>

#include "mainwindow/ViewAndFileCommand.hpp"

namespace editor::mainwindow {

/* window: the procedure's window; command: LOWORD(wParam); lParam: the message's. Returns true when the command is one
 * of this range, and the window procedure then returns 0; false leaves it to the other cases. */
bool HandleViewAndFileCommand(HWND window, uint32_t command, LPARAM lParam);

/* 0x408FB0 - 0x4098D6: zoom level 0 to 7 */
void SelectZoomLevel(HWND window, int32_t level);

/* not in the original: the mouse wheel zooms as in the game, one level of the tool bar per notch, forward zooms in */
void ZoomByWheel(HWND window, int32_t wheelDelta);

/* 0x409C4A (askForFile false: OpenPendingMap) */
void OpenMapCommand(HWND window, bool askForFile, LPARAM lParam);
/* 0x40A102 */
void SaveMapAsCommand(HWND window);
/* 0x409ABE */
void CheckMapCommand(HWND window);

} // namespace editor::mainwindow

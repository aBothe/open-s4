/* EditCommands.hpp - the WM_COMMAND cases of the map view's window procedure 0x4086C0 from 0x40B0C0 to 0x40BBA4: the
 * layer and marks toggles, the minimap and tool settings windows, and the save commands. They are not functions of the
 * original: they use the procedure's frame and leave through its epilogue, so nothing is hooked here. The port of
 * 0x4086C0 calls HandleEditCommand. Free functions: the window procedure has no class.
 *
 * Commands 0x6A, 0x9C54 and 0x9C9F (0x40B175 to 0x40B942) are in RandomMapCommands. The handlers of WM_NOTIFY,
 * WM_CLOSE, WM_TIMER and the mouse messages are not WM_COMMAND code: see WindowProcedure, WindowTimer, WindowMouse. */
#ifndef S4E_MAINWINDOW_EDITCOMMANDS_HPP
#define S4E_MAINWINDOW_EDITCOMMANDS_HPP

#include <stdint.h>
#include <windows.h>

namespace editor::mainwindow {

/* window: the procedure's window; command: LOWORD(wParam); lParam: the message's (not used by these cases). Returns true
 * when the command is one of this port, and the window procedure then returns 0; false leaves it to DefWindowProc. */
bool HandleEditCommand(HWND window, uint32_t command, LPARAM lParam);

} // namespace editor::mainwindow

#endif

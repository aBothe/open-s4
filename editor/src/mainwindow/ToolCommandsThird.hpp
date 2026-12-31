/* ToolCommandsThird.hpp - the WM_COMMAND cases 0x10, 0x9C74, 0x9C7D, 0x9C7E and 0x9C8E of the map view's window procedure
 * 0x4086C0 (their blocks are 0x40B06C, 0x40A411, 0x40A4C8 and 0x40A30C of the listing 0040a2b0.asm and 00408fb0.asm).
 * They use the procedure's frame and leave through its epilogue, so nothing is hooked here. Free functions: the window
 * procedure has no class. */
#ifndef S4E_MAINWINDOW_TOOLCOMMANDSTHIRD_HPP
#define S4E_MAINWINDOW_TOOLCOMMANDSTHIRD_HPP

#include <stdint.h>
#include <windows.h>

namespace editor::mainwindow {

/* window: the procedure's window; command: LOWORD(wParam); lParam: the message's. Returns true when the command is one
 * of the cases of this file, and the window procedure then returns 0; false leaves it to the other cases. */
bool HandleToolCommandThird(HWND window, uint32_t command, LPARAM lParam);

} // namespace editor::mainwindow

#endif

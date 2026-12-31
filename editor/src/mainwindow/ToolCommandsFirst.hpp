/* ToolCommandsFirst.hpp - the WM_COMMAND cases 0x9C68, 0x9C71, 0x9C72, 0x9C76 and 0x9C9B of the map view's window procedure
 * 0x4086C0 (their blocks lie in 0x40A2B0 to 0x40B0C0, the listing 0040a2b0.asm). They use the procedure's frame and leave
 * through its epilogue, so nothing is hooked here. Free functions: the window procedure has no class. */
#ifndef S4E_MAINWINDOW_TOOLCOMMANDSFIRST_HPP
#define S4E_MAINWINDOW_TOOLCOMMANDSFIRST_HPP

#include <stdint.h>
#include <windows.h>

namespace editor::mainwindow {

/* window: the procedure's window; command: LOWORD(wParam); lParam: the message's. Returns true when the command is one of
 * the cases of this file (0x9C68 at 0x40A929, 0x9C71 and 0x9C72 at 0x40A531, 0x9C76 at 0x40A621, 0x9C9B at 0x40A725), and
 * the window procedure then returns 0. False leaves it to the other cases. */
bool HandleToolCommandFirst(HWND window, uint32_t command, LPARAM lParam);

} // namespace editor::mainwindow

#endif

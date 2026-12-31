/* ToolCommands.hpp - the WM_COMMAND cases of the map view's window procedure 0x4086C0 whose code lies from 0x40A2B0 to
 * 0x40B0C0 (the listing 0040a2b0.asm). They use the procedure's frame and leave through its epilogue, so nothing is
 * hooked here. Free functions: the window procedure has no class. */
#ifndef S4E_MAINWINDOW_TOOLCOMMANDS_HPP
#define S4E_MAINWINDOW_TOOLCOMMANDS_HPP

#include <stdint.h>
#include <windows.h>

namespace editor::mainwindow {

/* window: the procedure's window; command: LOWORD(wParam); lParam: the message's. Returns true when the command is one
 * of the ported cases of this range, and the window procedure then returns 0; false leaves it to the other cases.
 * The other cases of the range are in ToolCommandsFirst, ToolCommandsSecond and ToolCommandsThird. */
bool HandleToolCommand(HWND window, uint32_t command, LPARAM lParam);

} // namespace editor::mainwindow

#endif

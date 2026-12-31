/* RandomMapCommands.hpp - the WM_COMMAND cases 0x6A (NewMapAfterLoadError), 0x9C54 and 0x9C9F of the map view's window
 * procedure 0x4086C0: the block at 0x40B175 to 0x40B942 of the listing 0040b0c0.asm. They are not functions of the
 * original: they use the procedure's frame and leave through its epilogue, so nothing is hooked here. Free functions: the
 * window procedure has no class.
 *
 * 0x6A asks for a new map and shows the list dialog 0x79 for 0x9C54 (its result is the map value); 0x9C9F asks for a
 * random map key (dialog 0x10B, 0x4085B0) and decodes its eight characters into the settings of a random map, which is
 * generated (0x424490) when the key is valid. */
#ifndef S4E_MAINWINDOW_RANDOMMAPCOMMANDS_HPP
#define S4E_MAINWINDOW_RANDOMMAPCOMMANDS_HPP

#include <stdint.h>
#include <windows.h>

namespace editor::mainwindow {

/* window: the procedure's window; command: LOWORD(wParam); lParam: the message's (not used by these cases). Returns true
 * when the command is one of 0x6A, 0x9C54 and 0x9C9F, and the window procedure then returns 0; false leaves it to the
 * other cases. */
bool HandleRandomMapCommand(HWND window, uint32_t command, LPARAM lParam);

} // namespace editor::mainwindow

#endif

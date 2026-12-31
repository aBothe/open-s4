/* ToolCommandsSecond.hpp - the WM_COMMAND cases 0x9C9C, 0x9C9D and 0x9C9E of the map view's window procedure 0x4086C0, whose
 * blocks lie in 0x40A2B0 to 0x40B0C0 (blocks 0x40AB4F, 0x40AD44 and 0x40AF05 of the listing 0040a2b0.asm). They use the
 * procedure's frame and leave through its epilogue, so nothing is hooked here. Free functions: the window procedure has no
 * class.
 *
 * The three cases are ported. Their blocks read the byte [esp + 0x13] of the procedure's frame (listing lines 721, 871 and
 * 984), which decides whether 0x4055A0 (RecreateGfxManager) is called. The procedure never writes that byte before these
 * cases run (its only writes are in the case 0x9C9F block of 0x40B0C0), so the original reads an uninitialised stack byte.
 * Decided with the coordinator: RecreateGfxManager is called unconditionally on these paths. The byte written to
 * [esp + 0x17] is past the argument area of RebuildRenderEnvironment and is never read again: it is not kept. */
#ifndef S4E_MAINWINDOW_TOOLCOMMANDSSECOND_HPP
#define S4E_MAINWINDOW_TOOLCOMMANDSSECOND_HPP

#include <stdint.h>
#include <windows.h>

namespace editor::mainwindow {

/* window: the procedure's window; command: LOWORD(wParam); lParam: the message's. Returns true when the command is one of
 * the ported cases, and the window procedure then returns 0; false leaves it to the other cases. Handles 0x9C9C, 0x9C9D
 * and 0x9C9E. */
bool HandleToolCommandSecond(HWND window, uint32_t command, LPARAM lParam);

} // namespace editor::mainwindow

#endif

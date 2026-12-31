/* EditorDialogMessages.hpp - message boxes and status bar texts of S4Editor.exe (0x410560, 0x410640, 0x410C30). */
#ifndef S4E_DIALOGS_EDITORDIALOGMESSAGES_HPP
#define S4E_DIALOGS_EDITORDIALOGMESSAGES_HPP

#include <stdint.h>
#include <windows.h>

namespace editor {
namespace dialogs {

/* 0x410560 (cdecl, five arguments; ret; no result). Writes the status bar of statusBar (SB_SETTEXT, parts 0 to 2): part 0
 * the size as "%d x %d" when size > -1; part 1 " X: %d Y: %d" unless cursorX is 30000 (0x7530); part 2 " %s" of text, or,
 * for a null text, the empty text once part 2 was shown. Guess: the editor's status bar. */
void __cdecl UpdateStatusBarParts(HWND statusBar, int32_t size, int32_t cursorX, int32_t cursorY, const char *text);

/* 0x410640 (cdecl, one argument: the window; ret; returns eax). When ConfirmationEnabled() is set, asks Yes/No/Cancel with the
 * shared text and caption. Yes sends WM_COMMAND 0x9C56 to the window; returns 0 for Cancel, else 1. Guess: a question
 * before a change is lost. */
int32_t __cdecl ConfirmWithYesNoCancel(HWND window);

/* 0x410C30 (cdecl, one argument: the code; ret; no result). Shows the shared message box for the codes 0x19D - 0x1A0,
 * 0x3E9 - 0x3EC, 0x3EE, 0x3EF, 0x2711 - 0x2713 and the codes 1, 2, 211 - 214, 227 - 232 (the last ones from a byte table at
 * 0x410CC4), only while ErrorMessagesEnabled() is set. Guess: error messages. */
void __cdecl ShowMessageForCode(int32_t code);

} // namespace dialogs
} // namespace editor

#endif

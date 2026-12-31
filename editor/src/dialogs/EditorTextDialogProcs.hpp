/* EditorTextDialogProcs.hpp - dialog procedures of S4Editor.exe at 0x40DA20 and 0x40DA70 (DLGPROC: stdcall, four arguments,
 * ret 0x10, result in eax). Each one does what its listing does; see dialogs_40a000.txt. */
#ifndef S4E_DIALOGS_EDITORTEXTDIALOGPROCS_HPP
#define S4E_DIALOGS_EDITORTEXTDIALOGPROCS_HPP

#include <windows.h>

namespace editor {
namespace dialogs {

/* 0x40DA20 (stdcall, ret 0x10; returns 1 when the message is handled, else 0). Guess: a small dialog with one button
 * (control 0x10) that closes it: WM_CLOSE and WM_COMMAND from any control end the dialog with 1 (only control 0x10 ends it
 * with EndDialog; both return 1 in the original). */
INT_PTR WINAPI CloseOnButtonDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x40DA70 (stdcall, ret 0x10; returns 1 when the message is handled, else 0). Guess: a dialog that shows a text in edit
 * control 0x3F4. WM_INITDIALOG keeps the LPARAM in EditTextSource() and shows the string at its second dword (an empty
 * string when that is 0). Notification 0x100 of a command clears the selection of the edit control (EM_SETSEL -1, 0);
 * control 0x10 and WM_CLOSE end the dialog with 1. */
INT_PTR WINAPI EditTextDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

} // namespace dialogs
} // namespace editor

#endif

/* EditorDialogProcs.hpp - dialog procedures of S4Editor.exe (DLGPROC: stdcall, four arguments, ret 0x10, result in eax). */
#ifndef S4E_DIALOGS_EDITORDIALOGPROCS_HPP
#define S4E_DIALOGS_EDITORDIALOGPROCS_HPP

#include <windows.h>

namespace editor {
namespace dialogs {

/* 0x410BA0 (stdcall, ret 0x10; returns 1 when the message is handled, else 0). Guess: an option dialog with one check box,
 * button 0x533, whose state is kept in CheckBox533Value(). */
INT_PTR WINAPI CheckBoxDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x410430 (stdcall, ret 0x10; returns 1 when the message is handled, else 0). Guess: a dialog that lists the 13 values of
 * ChoiceValues() as "%d x %d" (map sizes, by their use) in a list box 0x3F2; OK returns the chosen value. */
INT_PTR WINAPI ListChoiceDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* 0x410080 (stdcall, ret 0x10; returns 1 when the message is handled, else 0). Guess: the option dialog with two radio
 * groups (0x4EE - 0x4F3), a radio group of five sizes (0x4F8 - 0x4FC) and two check boxes (0x4F6, 0x4F7); OK commits the
 * settings. The LPARAM 2 selects the second mode (SecondModeFlag). */
INT_PTR WINAPI SettingsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

} // namespace dialogs
} // namespace editor

#endif

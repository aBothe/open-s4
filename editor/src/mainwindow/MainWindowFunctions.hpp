/* MainWindowFunctions.hpp - the rebuilt functions of the mainwindow range of S4Editor.exe (see editor\hooks\mainwindow.txt).
 * Each one is a plain function of the original's convention: cdecl with the caller popping the arguments, or the window
 * procedure of a dialog (stdcall, four arguments, ret 0x10). */
#ifndef S4E_MAINWINDOW_MAINWINDOWFUNCTIONS_HPP
#define S4E_MAINWINDOW_MAINWINDOWFUNCTIONS_HPP

#include <stdint.h>
#include <windows.h>

namespace editor::mainwindow {

/* 0x408660 (cdecl, three arguments: the string ids of the message text, the caption and the third buffer; ret; no
 * result). Loads each id that is not 0 with LoadStringA from LanguageModule() (2048 bytes) into its buffer, in that order. */
void LoadTextBuffers(uint32_t messageTextId, uint32_t captionId, uint32_t thirdTextId);

/* 0x4076B0 (cdecl, three arguments: the dialog, the record index, the table of records; ret; no result). Each record has
 * 16 dwords (0x40 bytes). For the 16 combo boxes 0x55D, 0x55F, 0x561, 0x563, 0x565, 0x567, 0x569, 0x56B, 0x55E, 0x560,
 * 0x562, 0x564, 0x566, 0x568, 0x56A, 0x56C, sends CB_SETCURSEL with the record's dword as the item index. Guess: the
 * per-item settings of a dialog, one record per item of a list. */
void SetComboBoxSelections(HWND dialog, int32_t recordIndex, const int32_t (*records)[16]);

/* 0x4085B0 (stdcall, four arguments; ret 0x10; returns 1 when the message is handled, else 0). Guess: a dialog that asks
 * for a name of up to 30 characters (edit control 0x3F4). WM_INITDIALOG shows CurrentNameText() and keeps the LPARAM as
 * NameBuffer(); OK copies the text into NameBuffer() and ends with 0x100; Cancel and WM_CLOSE end with -1. */
INT_PTR WINAPI NameDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

} // namespace editor::mainwindow

#endif

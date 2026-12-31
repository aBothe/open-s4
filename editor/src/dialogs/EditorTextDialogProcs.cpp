/* EditorTextDialogProcs.cpp - dialog procedures of S4Editor.exe at 0x40DA20 and 0x40DA70 (see EditorTextDialogProcs.hpp). */
#include <stdint.h>
#include <windows.h>

#include "dialogs/EditorTextDialogGlobals.hpp"
#include "dialogs/EditorTextDialogProcs.hpp"
#include "NotificationCode.hpp"
#include "controls/ReportControl.hpp"

namespace editor {
namespace dialogs {
namespace {

constexpr int kCloseButtonId = 0x10;

/* the text shown when the record has no text (the original uses the MSVCP60 empty string, which holds only the NUL) */
const char kEmptyText[] = "";

} // namespace

/* 0x40DA20 (stdcall, four arguments; ret 0x10; returns 1 when the message is handled, else 0). */
INT_PTR WINAPI CloseOnButtonDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM)
{
    switch (message) {
    case WM_CLOSE:
        EndDialog(dialog, 1);
        return 1;
    case WM_COMMAND:
        if (static_cast<uint16_t>(wParam) == kCloseButtonId)
            EndDialog(dialog, 1);
        return 1;
    default:
        return 0;
    }
}

/* 0x40DA70 (stdcall, four arguments; ret 0x10; returns 1 when the message is handled, else 0). */
INT_PTR WINAPI EditTextDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CLOSE:
        EndDialog(dialog, 1);
        return 1;
    case WM_INITDIALOG: {
        EditTextSource() = lParam;
        /* second dword of the record: a char pointer, the empty text when it is 0 */
        const char *text = *reinterpret_cast<const char *const *>(static_cast<uintptr_t>(lParam) + 4);
        if (text == nullptr)
            text = kEmptyText;
        SetDlgItemTextA(dialog, ReportControl::Text, text);
        return 1;
    }
    case WM_COMMAND: {
        const uint32_t notification = static_cast<uint32_t>(wParam) >> 16;
        if (notification == NotificationCode::EditSetFocus)
            SendMessageA(GetDlgItem(dialog, ReportControl::Text), EM_SETSEL, static_cast<WPARAM>(-1), 0);
        if (static_cast<uint16_t>(wParam) == kCloseButtonId)
            EndDialog(dialog, 1);
        return 1;
    }
    default:
        return 0;
    }
}

} // namespace dialogs
} // namespace editor

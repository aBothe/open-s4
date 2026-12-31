/* MainWindowRandomMapKeyDialog.cpp - RandomMapKeyDialogProc (0x4085B0), see MainWindowFunctions.hpp. */
#include "mainwindow/MainWindowFunctions.hpp"

#include "mainwindow/MainWindowGlobals.hpp"
#include "controls/RandomMapKeyControl.hpp"

namespace editor::mainwindow {

namespace {

constexpr int kNameMaximumLength = 0x1E; /* 30 characters, the size passed to GetDlgItemTextA */
constexpr INT_PTR kEndedWithNameAccepted = 0x100;
constexpr INT_PTR kEndedWithoutResult = -1;

} // namespace

/* 0x4085B0 (stdcall, four arguments; ret 0x10; returns 1 when the message is handled, else 0). */
INT_PTR WINAPI RandomMapKeyDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CLOSE:
        EndDialog(dialog, kEndedWithoutResult);
        return 1;
    case WM_INITDIALOG:
        SetDlgItemTextA(dialog, RandomMapKeyControl::Key, CurrentNameText());
        NameBuffer() = reinterpret_cast<char *>(lParam);
        return 1;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            GetDlgItemTextA(dialog, RandomMapKeyControl::Key, NameBuffer(), kNameMaximumLength);
            EndDialog(dialog, kEndedWithNameAccepted);
            return 1;
        case IDCANCEL:
            EndDialog(dialog, kEndedWithoutResult);
            return 1;
        default:
            return 1;
        }
    default:
        return 0;
    }
}

} // namespace editor::mainwindow

/* EditorDialogMessages.cpp - message boxes and status bar texts of S4Editor.exe (see EditorDialogMessages.hpp). The calls to
 * mainwindow::LoadTextBuffers (0x408660) are made in the original's order, before the first flag test. */
#include <stdint.h>
#include <stdio.h>
#include <windows.h>

#include "dialogs/EditorDialogGlobals.hpp"
#include "dialogs/EditorDialogMessages.hpp"
#include "ControlMessage.hpp"
#include "WindowMessage.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "util/BoundedText.hpp"

namespace editor {
namespace dialogs {
namespace {

constexpr int32_t kNoCursorPosition = 0x7530;   /* 30000: the caller has no position for part 1 */
constexpr WPARAM kStatusPartSize = 0;
constexpr WPARAM kStatusPartPosition = 1;
constexpr WPARAM kStatusPartText = 2;
constexpr WPARAM kConfirmYesCommandId = 0x9C56;
constexpr UINT kMessageBoxFlagsOfCode = 0x2040; /* MB_TASKMODAL | MB_ICONINFORMATION */
constexpr UINT kConfirmFlags = 0x23;            /* MB_YESNOCANCEL | MB_ICONQUESTION */

/* ShowMessageForCode: whether the code of 0x410C30 selects the message. The codes 1 .. 0xE8 are selected by a byte table at
 * 0x410CC4 (index code - 1, 0 selects): only the codes listed here are 0, the others are 1. */
bool SelectsMessageForCode(int32_t code)
{
    if (code > 0x1A0) {
        if (code > 0x3EF)
            return code >= 0x2711 && code <= 0x2713;
        return code >= 0x3EE || (code >= 0x3E9 && code <= 0x3EC);
    }
    if (code >= 0x19D)
        return true;
    const uint32_t index = static_cast<uint32_t>(code) - 1;
    if (index > 0xE7)
        return false;
    return code == 1 || code == 2 || (code >= 211 && code <= 214) || (code >= 227 && code <= 232);
}

} // namespace

/* 0x410560 (cdecl, five arguments; ret; no result). See EditorDialogMessages.hpp. */
void __cdecl UpdateStatusBarParts(HWND statusBar, int32_t size, int32_t cursorX, int32_t cursorY, const char *text)
{
    if (size > -1) {
        mainwindow::LoadTextBuffers(0x22, 0, 0);
        util::FormatText(StatusPartZeroBuffer(), kStatusPartZeroBufferBytes, SharedTextBuffer(), size, size);
        SendMessageA(statusBar, ControlMessage::StatusBarSetText, kStatusPartSize, reinterpret_cast<LPARAM>(StatusPartZeroBuffer()));
    }

    if (cursorX != kNoCursorPosition) {
        util::FormatText(StatusPartOneBuffer(), kStatusPartOneBufferBytes, " X: %d Y: %d", cursorX, cursorY);
        SendMessageA(statusBar, ControlMessage::StatusBarSetText, kStatusPartPosition, reinterpret_cast<LPARAM>(StatusPartOneBuffer()));
    }

    if (text != nullptr) {
        util::FormatText(StatusPartTwoBuffer(), kStatusPartTwoBufferBytes, " %s", text);
        SendMessageA(statusBar, ControlMessage::StatusBarSetText, kStatusPartText, reinterpret_cast<LPARAM>(StatusPartTwoBuffer()));
        StatusPartTwoShown() = 1;
        return;
    }

    if (StatusPartTwoShown() != 0) {
        StatusPartTwoShown() = 0; /* cleared before the text is sent, as in the original */
        SendMessageA(statusBar, ControlMessage::StatusBarSetText, kStatusPartText, reinterpret_cast<LPARAM>(EmptyStatusPartTwoText()));
    }
}

/* 0x410640 (cdecl, one argument: the window; ret; returns eax). See EditorDialogMessages.hpp. */
int32_t __cdecl ConfirmWithYesNoCancel(HWND window)
{
    mainwindow::LoadTextBuffers(0x24, 0x189, 0);
    if (ConfirmationEnabled() == 0)
        return 1;

    const int answer = MessageBoxA(window, SharedTextBuffer(), SharedCaptionBuffer(), kConfirmFlags);
    if (answer == IDYES) {
        SendMessageA(window, WindowMessage::Command, kConfirmYesCommandId, 0);
        return 1;
    }
    if (answer == IDCANCEL)
        return 0;
    return 1;
}

/* 0x410C30 (cdecl, one argument: the code; ret; no result). See EditorDialogMessages.hpp. */
void __cdecl ShowMessageForCode(int32_t code)
{
    if (!SelectsMessageForCode(code))
        return;
    if (ErrorMessagesEnabled() == 0)
        return;

    mainwindow::LoadTextBuffers(0x18C, 0x189, 0);
    MessageBoxA(nullptr, SharedTextBuffer(), SharedCaptionBuffer(), kMessageBoxFlagsOfCode);
}

} // namespace dialogs
} // namespace editor

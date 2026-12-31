/* LandscapeBrushDialog.cpp - 0x407840, see LargeDialogProcs.hpp. */
#include "dialogs/LargeDialogProcs.hpp"

#include <string.h>

#include "ControlMessage.hpp"
#include "Original.hpp"
#include "WindowMessage.hpp"
#include "controls/BrushControl.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/ObjectRecordTableEntry.hpp"

namespace editor::dialogs {

namespace {

constexpr int32_t kObjectBoxes[8] = {
    BrushControl::Object1, BrushControl::Object2, BrushControl::Object3, BrushControl::Object4,
    BrushControl::Object5, BrushControl::Object6, BrushControl::Object7, BrushControl::Object8,
};

constexpr int32_t kFrequencyBoxes[8] = {
    BrushControl::Frequency1, BrushControl::Frequency2, BrushControl::Frequency3, BrushControl::Frequency4,
    BrushControl::Frequency5, BrushControl::Frequency6, BrushControl::Frequency7, BrushControl::Frequency8,
};

void AddString(HWND dialog, int32_t controlId, const char *text)
{
    SendMessageA(GetDlgItem(dialog, controlId), ControlMessage::ComboBoxAddString, 0, reinterpret_cast<LPARAM>(text));
}

void AddToAll(HWND dialog, const int32_t (&controlIds)[8], const char *text)
{
    for (int32_t controlId : controlIds)
        AddString(dialog, controlId, text);
}

/* the strings of LoadTextBuffers into all frequency boxes: text, caption and, when its id is not 0, the third one */
void AddFrequencies(HWND dialog, uint32_t textId, uint32_t captionId, uint32_t thirdId)
{
    mainwindow::LoadTextBuffers(textId, captionId, thirdId);
    AddToAll(dialog, kFrequencyBoxes, mainwindow::MessageTextBuffer());
    AddToAll(dialog, kFrequencyBoxes, mainwindow::MessageCaptionBuffer());
    if (thirdId != 0)
        AddToAll(dialog, kFrequencyBoxes, mainwindow::ThirdTextBuffer());
}

void AddBrushNumbers(HWND dialog, uint32_t textId, uint32_t captionId, uint32_t thirdId)
{
    mainwindow::LoadTextBuffers(textId, captionId, thirdId);
    AddString(dialog, BrushControl::BrushNumber, mainwindow::MessageTextBuffer());
    AddString(dialog, BrushControl::BrushNumber, mainwindow::MessageCaptionBuffer());
    if (thirdId != 0)
        AddString(dialog, BrushControl::BrushNumber, mainwindow::ThirdTextBuffer());
}

void Initialize(HWND dialog)
{
    memcpy(mainwindow::EditedBrushes(), mainwindow::ConfirmedBrushes(), sizeof(mainwindow::EditedBrushes()));

    const mainwindow::ObjectRecordTableEntry *entries = &OriginalGlobal<mainwindow::ObjectRecordTableEntry>(0x44F0C0);
    for (int index = 0; index < 541; ++index) {
        if (entries[index].category != 0x1F5)
            continue;
        mainwindow::LoadTextBuffers(entries[index].nameStringId, 0, 0);
        AddToAll(dialog, kObjectBoxes, mainwindow::MessageTextBuffer());
    }

    AddFrequencies(dialog, 0x342, 0x343, 0x344);
    AddFrequencies(dialog, 0x345, 0x346, 0x347);
    AddFrequencies(dialog, 0x348, 0x349, 0);
    AddBrushNumbers(dialog, 0x34A, 0x34B, 0x34C);
    AddBrushNumbers(dialog, 0x34D, 0x34E, 0x34F);
    AddBrushNumbers(dialog, 0x350, 0x351, 0);

    SendMessageA(GetDlgItem(dialog, BrushControl::BrushNumber), ControlMessage::ComboBoxSetCurrentSelection,
                 static_cast<WPARAM>(mainwindow::ConfirmedBrushNumber()), 0);
    mainwindow::EditedBrushNumber() = mainwindow::ConfirmedBrushNumber();
    mainwindow::SetComboBoxSelections(dialog, mainwindow::ConfirmedBrushNumber(), mainwindow::EditedBrushes());
}

int32_t CurrentSelection(HWND dialog, int32_t controlId)
{
    return static_cast<int32_t>(SendMessageA(GetDlgItem(dialog, controlId), ControlMessage::ComboBoxGetCurrentSelection, 0, 0));
}

void HandleCommand(HWND dialog, int32_t controlId)
{
    if (controlId == IDOK) {
        memcpy(mainwindow::ConfirmedBrushes(), mainwindow::EditedBrushes(), sizeof(mainwindow::ConfirmedBrushes()));
        mainwindow::ConfirmedBrushNumber() = CurrentSelection(dialog, BrushControl::BrushNumber);
        EndDialog(dialog, 1);
    } else if (controlId == IDCANCEL) {
        EndDialog(dialog, 0);
    } else if (controlId == BrushControl::BrushNumber) {
        mainwindow::EditedBrushNumber() = CurrentSelection(dialog, controlId);
        mainwindow::SetComboBoxSelections(dialog, mainwindow::EditedBrushNumber(), mainwindow::EditedBrushes());
    } else if (controlId >= BrushControl::Object1 && controlId <= BrushControl::Frequency8) {
        /* the ids alternate object, frequency; a brush holds its 8 objects first, then its 8 frequencies */
        const int32_t offset = controlId - BrushControl::Object1;
        const int32_t value = CurrentSelection(dialog, controlId);
        mainwindow::EditedBrushes()[mainwindow::EditedBrushNumber()][offset / 2 + (offset % 2) * 8] = value;
    }
}

} // namespace

INT_PTR WINAPI LandscapeBrushDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM)
{
    switch (message) {
    case WM_CLOSE:
        EndDialog(dialog, 0);
        return 1;
    case WindowMessage::InitDialog:
        Initialize(dialog);
        return 1;
    case WindowMessage::Command:
        HandleCommand(dialog, LOWORD(wParam));
        return 1;
    default:
        return 0;
    }
}

} // namespace editor::dialogs

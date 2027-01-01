/* EditorDialogProcs.cpp - dialog procedures of S4Editor.exe (see EditorDialogProcs.hpp). Each one does what its listing does,
 * including the order of the calls and the values written to the globals. */
#include <stdint.h>
#include <stdio.h>
#include <windows.h>

#include "dialogs/EditorDialogGlobals.hpp"
#include "dialogs/EditorDialogProcs.hpp"
#include "ControlMessage.hpp"
#include "controls/ContourControl.hpp"
#include "controls/ExportNoticeControl.hpp"
#include "controls/MapSizeControl.hpp"
#include "util/BoundedText.hpp"

namespace editor {
namespace dialogs {
namespace {

constexpr int kChoiceCount = 13;

/* the value the dialog's LPARAM must have to select the second mode */
constexpr LPARAM kSecondModeLParam = 2;

/* the radio button of group C and its value for a stored group C value (guess: the sizes 1, 2, 3, 5 and 8) */
void SelectRadioGroupC(int32_t committedValue, int &buttonId, int32_t &value)
{
    switch (committedValue) {
    case 1:
        buttonId = ContourControl::ToolWidthPoint;
        value = 1;
        return;
    case 2:
        buttonId = ContourControl::ToolWidthSmall;
        value = 2;
        return;
    case 3:
        buttonId = ContourControl::ToolWidthMedium;
        value = 3;
        return;
    case 5:
        buttonId = ContourControl::ToolWidthWide;
        value = 5;
        return;
    default: /* 4 and everything else */
        buttonId = ContourControl::ToolWidthVeryWide;
        value = 8;
        return;
    }
}

/* the radio group A value of a stored value: 0, 1, or 2 for anything else */
int32_t RadioGroupAValueOf(int32_t committedValue)
{
    if (committedValue == 0)
        return 0;
    if (committedValue == 1)
        return 1;
    return 2;
}

/* the radio group B value of a stored value: 0, 1, or 2 for anything else */
int32_t RadioGroupBValueOf(int32_t committedValue)
{
    if (committedValue == 0)
        return 0;
    if (committedValue == 1)
        return 1;
    return 2;
}

/* WM_INITDIALOG of SettingsDialogProc (0x41026D): sets the controls from the committed settings */
void InitializeSettingsControls(HWND dialog, LPARAM lParam)
{
    const int32_t modeFlag = lParam == kSecondModeLParam ? 1 : 0;

    int groupCButtonId = 0;
    int32_t groupCValue = 0;
    SelectRadioGroupC(CommittedRadioGroupC(), groupCButtonId, groupCValue);
    RadioGroupCChoice() = groupCValue;
    CheckRadioButton(dialog, ContourControl::ToolWidthPoint, ContourControl::ToolWidthVeryWide, groupCButtonId);

    const int32_t groupAValue = RadioGroupAValueOf(CommittedRadioGroupA());
    RadioGroupAChoice() = groupAValue;
    CheckRadioButton(dialog, ContourControl::HeightDifferenceLow, ContourControl::HeightDifferenceHigh, ContourControl::HeightDifferenceLow + groupAValue);

    const int32_t groupBValue = RadioGroupBValueOf(CommittedRadioGroupB());
    RadioGroupBChoice() = groupBValue;
    CheckRadioButton(dialog, ContourControl::PeakCountLow, ContourControl::PeakCountHigh, ContourControl::PeakCountLow + groupBValue);

    SecondModeFlag() = modeFlag;
    CommittedModeFlag() = modeFlag;
    CheckDlgButton(dialog, ContourControl::MountainMode, CommittedFirstCheckBox() != 0 ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(dialog, ContourControl::MultipleToolWidths, CommittedSecondCheckBox() != 0 ? BST_CHECKED : BST_UNCHECKED);
}

/* WM_COMMAND of SettingsDialogProc (0x410080): a radio button or check box changes the current settings; OK copies them to
 * the committed ones and closes; Cancel closes with 0 */
void HandleSettingsCommand(HWND dialog, uint16_t controlId)
{
    switch (controlId) {
    case IDOK:
        CommittedRadioGroupA() = RadioGroupAChoice();
        CommittedRadioGroupB() = RadioGroupBChoice();
        CommittedModeFlag() = SecondModeFlag();
        CommittedFirstCheckBox() = FirstCheckBoxChecked();
        CommittedSecondCheckBox() = SecondCheckBoxChecked();
        CommittedRadioGroupC() = RadioGroupCChoice();
        EndDialog(dialog, 1);
        return;
    case IDCANCEL:
        EndDialog(dialog, 0);
        return;
    case ContourControl::HeightDifferenceLow:
        RadioGroupAChoice() = 0;
        return;
    case ContourControl::HeightDifferenceMedium:
        RadioGroupAChoice() = 1;
        return;
    case ContourControl::HeightDifferenceHigh:
        RadioGroupAChoice() = 2;
        return;
    case ContourControl::PeakCountLow:
        RadioGroupBChoice() = 0;
        return;
    case ContourControl::PeakCountMedium:
        RadioGroupBChoice() = 1;
        return;
    case ContourControl::PeakCountHigh:
        RadioGroupBChoice() = 2;
        return;
    case ContourControl::MountainMode:
        FirstCheckBoxChecked() = IsDlgButtonChecked(dialog, ContourControl::MountainMode) == BST_CHECKED ? 1 : 0;
        return;
    case ContourControl::MultipleToolWidths:
        SecondCheckBoxChecked() = IsDlgButtonChecked(dialog, ContourControl::MultipleToolWidths) == BST_CHECKED ? 1 : 0;
        return;
    case ContourControl::ToolWidthPoint:
        RadioGroupCChoice() = 1;
        return;
    case ContourControl::ToolWidthSmall:
        RadioGroupCChoice() = 2;
        return;
    case ContourControl::ToolWidthMedium:
        RadioGroupCChoice() = 3;
        return;
    case ContourControl::ToolWidthWide:
        RadioGroupCChoice() = 5;
        return;
    case ContourControl::ToolWidthVeryWide:
        RadioGroupCChoice() = 8;
        return;
    default:
        return;
    }
}

} // namespace

/* 0x410BA0 (stdcall, ret 0x10; returns 1 when the message is handled, else 0). Guess: an option dialog with one check box. */
INT_PTR WINAPI CheckBoxDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM)
{
    switch (message) {
    case WM_CLOSE:
        EndDialog(dialog, 1);
        return 1;
    case WM_INITDIALOG:
        CheckDlgButton(dialog, ExportNoticeControl::DoNotShowAgain, BST_UNCHECKED);
        return 1;
    case WM_COMMAND:
        if (static_cast<uint16_t>(wParam) == IDOK) {
            EndDialog(dialog, 1);
            return 1;
        }
        if (static_cast<uint16_t>(wParam) == ExportNoticeControl::DoNotShowAgain)
            CheckBox533Value() = IsDlgButtonChecked(dialog, ExportNoticeControl::DoNotShowAgain) == BST_UNCHECKED ? 1 : 0;
        return 1;
    default:
        return 0;
    }
}

/* 0x410430 (stdcall, ret 0x10; returns 1 when the message is handled, else 0). Guess: a list of the 13 ChoiceValues() as
 * "%d x %d"; OK returns the chosen value, Cancel and the close button return -1 (guess: no choice). */
INT_PTR WINAPI ListChoiceDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM)
{
    switch (message) {
    case WM_CLOSE:
        EndDialog(dialog, -1);
        return 1;
    case WM_INITDIALOG: {
        ChoiceListBox() = GetDlgItem(dialog, MapSizeControl::SizeList);
        for (int index = 0; index < kChoiceCount; ++index) {
            const int32_t value = ChoiceValues()[index];
            char text[16];
            util::FormatText(text, "%d x %d", value, value);
            SendMessageA(ChoiceListBox(), ControlMessage::ListBoxAddString, 0, reinterpret_cast<LPARAM>(text));
            SendMessageA(ChoiceListBox(), ControlMessage::ListBoxSetCurrentSelection, 0, 0);
            SetFocus(ChoiceListBox());
        }
        return 1;
    }
    case WM_COMMAND: {
        const uint16_t controlId = static_cast<uint16_t>(wParam);
        if (controlId == IDOK) {
            const LRESULT selection = SendMessageA(ChoiceListBox(), ControlMessage::ListBoxGetCurrentSelection, 0, 0);
            if (selection > -1 && selection < kChoiceCount)
                EndDialog(dialog, ChoiceValues()[selection]);
            else
                EndDialog(dialog, 0);
            return 1;
        }
        if (controlId == IDCANCEL)
            EndDialog(dialog, -1);
        return 1;
    }
    default:
        return 0;
    }
}

/* 0x410080 (stdcall, ret 0x10; returns 1 when the message is handled, else 0). Guess: the option dialog with two radio groups,
 * a radio group of five sizes and two check boxes. The result is 1 except for an unhandled message. */
INT_PTR WINAPI SettingsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CLOSE:
        EndDialog(dialog, 0);
        return 1;
    case WM_INITDIALOG:
        InitializeSettingsControls(dialog, lParam);
        return 1;
    case WM_COMMAND:
        HandleSettingsCommand(dialog, static_cast<uint16_t>(wParam));
        return 1;
    default:
        return 0;
    }
}

} // namespace dialogs
} // namespace editor

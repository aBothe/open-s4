/* RandomMapDialog.cpp - 0x407220, see LargeDialogProcs.hpp. */
#include "dialogs/LargeDialogProcs.hpp"

#include "ControlMessage.hpp"
#include "WindowMessage.hpp"
#include "controls/RandomMapControl.hpp"
#include "editing/EditingRandomSequence.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeFunctions.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"

namespace editor::dialogs {

namespace {

void ShowKey(HWND dialog)
{
    mainwindow::ShowRandomMapKey(&mainwindow::RandomMapParameters(), dialog, RandomMapControl::KeyText);
}

int32_t CurrentSelection(HWND dialog, int32_t controlId)
{
    return static_cast<int32_t>(SendMessageA(GetDlgItem(dialog, controlId), ControlMessage::ComboBoxGetCurrentSelection, 0, 0));
}

void AddString(HWND comboBox, const char *text)
{
    SendMessageA(comboBox, ControlMessage::ComboBoxAddString, 0, reinterpret_cast<LPARAM>(text));
}

/* loads three strings and adds them as three items */
void AddThreeStrings(HWND comboBox, uint32_t firstId, uint32_t secondId, uint32_t thirdId)
{
    mainwindow::LoadTextBuffers(firstId, secondId, thirdId);
    AddString(comboBox, mainwindow::MessageTextBuffer());
    AddString(comboBox, mainwindow::MessageCaptionBuffer());
    AddString(comboBox, mainwindow::ThirdTextBuffer());
}

void SelectItem(HWND comboBox, int32_t index)
{
    SendMessageA(comboBox, ControlMessage::ComboBoxSetCurrentSelection, static_cast<WPARAM>(index), 0);
}

void Initialize(HWND dialog, mainwindow::RandomMapKeyParameters *result)
{
    mainwindow::RandomMapKeyParameters &parameters = mainwindow::RandomMapParameters();
    mainwindow::RandomMapDialogResult() = result;
    parameters = *result;

    const HWND landMass = GetDlgItem(dialog, RandomMapControl::LandMass);
    AddThreeStrings(landMass, 0x31A, 0x31B, 0x31C);
    AddThreeStrings(landMass, 0x31D, 0x31E, 0x31F);
    AddThreeStrings(landMass, 0x320, 0x321, 0x322);
    SelectItem(landMass, parameters.landMassPercent / 10 - 1);

    const HWND resources = GetDlgItem(dialog, RandomMapControl::Resources);
    AddThreeStrings(resources, 0x323, 0x324, 0x325);
    SelectItem(resources, parameters.resources / 5 - 1);

    const HWND mirroring = GetDlgItem(dialog, RandomMapControl::Mirroring);
    AddThreeStrings(mirroring, 0x326, 0x327, 0x328);
    mainwindow::LoadTextBuffers(0x329, 0x32A, 0x328);
    AddString(mirroring, mainwindow::MessageTextBuffer());
    SelectItem(mirroring, parameters.mirroring - 1);

    CheckDlgButton(dialog, RandomMapControl::LandscapeOnly, parameters.landscapeOnly != 0);
    if (GetDlgItemInt(dialog, RandomMapControl::Seed, nullptr, FALSE) != static_cast<UINT>(parameters.seed))
        SetDlgItemInt(dialog, RandomMapControl::Seed, static_cast<UINT>(parameters.seed), FALSE);
    ShowKey(dialog);
}

void HandleCommand(HWND dialog, int32_t controlId)
{
    mainwindow::RandomMapKeyParameters &parameters = mainwindow::RandomMapParameters();
    switch (controlId) {
    case IDOK:
        *mainwindow::RandomMapDialogResult() = parameters;
        EndDialog(dialog, 1);
        break;
    case IDCANCEL:
        EndDialog(dialog, 0);
        break;
    case RandomMapControl::Seed:
        parameters.seed = static_cast<int32_t>(GetDlgItemInt(dialog, RandomMapControl::Seed, nullptr, FALSE));
        if (parameters.seed > 999999) {
            parameters.seed = 999999;
            SetDlgItemInt(dialog, RandomMapControl::Seed, 999999, FALSE);
        }
        ShowKey(dialog);
        break;
    case RandomMapControl::LandMass:
        parameters.landMassPercent = (CurrentSelection(dialog, controlId) + 1) * 10;
        ShowKey(dialog);
        break;
    case RandomMapControl::Mirroring:
        parameters.mirroring = CurrentSelection(dialog, controlId) + 1;
        ShowKey(dialog);
        break;
    case RandomMapControl::Resources:
        parameters.resources = (CurrentSelection(dialog, controlId) + 1) * 5;
        ShowKey(dialog);
        break;
    case RandomMapControl::NewSeed: {
        const uint32_t high = editing::RandomSequence::NextBelow(0xE);
        const uint32_t low = editing::RandomSequence::NextBelow(0xFFFF);
        parameters.seed = static_cast<int32_t>((high << 16) + low);
        if (GetDlgItemInt(dialog, RandomMapControl::Seed, nullptr, FALSE) != static_cast<UINT>(parameters.seed))
            SetDlgItemInt(dialog, RandomMapControl::Seed, static_cast<UINT>(parameters.seed), FALSE);
        ShowKey(dialog);
        break;
    }
    case RandomMapControl::LandscapeOnly:
        parameters.landscapeOnly = IsDlgButtonChecked(dialog, RandomMapControl::LandscapeOnly) == BST_CHECKED;
        ShowKey(dialog);
        break;
    default:
        break;
    }
}

} // namespace

INT_PTR WINAPI RandomMapDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CLOSE:
        EndDialog(dialog, 0);
        return 1;
    case WindowMessage::InitDialog:
        Initialize(dialog, reinterpret_cast<mainwindow::RandomMapKeyParameters *>(lParam));
        return 1;
    case WindowMessage::Command:
        HandleCommand(dialog, LOWORD(wParam));
        return 1;
    default:
        return 0;
    }
}

} // namespace editor::dialogs

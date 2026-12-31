/* MapSettingsDialog.cpp - 0x40FAC0, see LargeDialogProcs.hpp. */
#include "dialogs/LargeDialogProcs.hpp"

#include "ControlMessage.hpp"
#include "WindowMessage.hpp"
#include "controls/MapSettingsControl.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"

namespace editor::dialogs {

namespace {

using mainwindow::MapSettings;

void CheckOption(HWND dialog, int32_t controlId, uint32_t option)
{
    CheckDlgButton(dialog, controlId, (mainwindow::EditedMapSettings().options & option) != 0);
}

void StoreOption(HWND dialog, int32_t controlId, uint32_t option)
{
    if (IsDlgButtonChecked(dialog, controlId) == BST_CHECKED)
        mainwindow::EditedMapSettings().options |= option;
    else
        mainwindow::EditedMapSettings().options &= ~option;
}

void Initialize(HWND dialog)
{
    MapSettings &settings = mainwindow::EditedMapSettings();
    settings = mainwindow::ConfirmedMapSettings();

    const HWND stackAmount = GetDlgItem(dialog, MapSettingsControl::StackAmount);
    mainwindow::LoadTextBuffers(0x1F, 0x20, 0x21);
    const char *const texts[3] = {mainwindow::MessageTextBuffer(), mainwindow::MessageCaptionBuffer(), mainwindow::ThirdTextBuffer()};
    for (const char *text : texts)
        SendMessageA(stackAmount, ControlMessage::ComboBoxAddString, 0, reinterpret_cast<LPARAM>(text));
    SendMessageA(stackAmount, ControlMessage::ComboBoxSetCurrentSelection, static_cast<WPARAM>(settings.stackAmount - 1), 0);

    const int32_t mapType = settings.modeFlags == 0 || settings.modeFlags == MapSettings::ModeCooperation
                                ? MapSettingsControl::MapTypeA
                                : MapSettingsControl::MapTypeB;
    CheckRadioButton(dialog, MapSettingsControl::MapTypeA, MapSettingsControl::MapTypeB, mapType);

    int32_t gameMode;
    if (settings.modeFlags <= MapSettings::ModeMapTypeB) {
        EnableWindow(GetDlgItem(dialog, MapSettingsControl::EconomyMode), TRUE);
        gameMode = MapSettingsControl::ConflictMode;
    } else {
        CheckDlgButton(dialog, MapSettingsControl::EconomyMode, BST_UNCHECKED);
        EnableWindow(GetDlgItem(dialog, MapSettingsControl::EconomyMode), FALSE);
        settings.options &= ~MapSettings::OptionEconomyMode;
        gameMode = MapSettingsControl::CooperationMode;
    }
    CheckRadioButton(dialog, MapSettingsControl::ConflictMode, MapSettingsControl::CooperationMode, gameMode);

    CheckOption(dialog, MapSettingsControl::EconomyMode, MapSettings::OptionEconomyMode);
    CheckOption(dialog, MapSettingsControl::UnlabelledOption, MapSettings::OptionUnlabelled);
    CheckOption(dialog, MapSettingsControl::NoMapPreview, MapSettings::OptionNoMapPreview);
    CheckOption(dialog, MapSettingsControl::FixedPlayerCount, MapSettings::OptionFixedPlayerCount);
    CheckOption(dialog, MapSettingsControl::ChangeAlliancesAtStart, MapSettings::OptionChangeAlliancesAtStart);

    BOOL allianceChangeEnabled = TRUE;
    if (mainwindow::AllianceChangeBlocked() != 0) {
        /* the original clears the bit in the confirmed settings (0x45719C), not in the edited ones */
        mainwindow::ConfirmedMapSettings().options &= ~MapSettings::OptionChangeAlliancesAtStart;
        CheckDlgButton(dialog, MapSettingsControl::ChangeAlliancesAtStart, BST_UNCHECKED);
        allianceChangeEnabled = FALSE;
    }
    EnableWindow(GetDlgItem(dialog, MapSettingsControl::ChangeAlliancesAtStart), allianceChangeEnabled);

    CheckOption(dialog, MapSettingsControl::ChangeableAtStart, MapSettings::OptionChangeableAtStart);
    CheckOption(dialog, MapSettingsControl::AddOnFlag, MapSettings::OptionAddOnFlag);
    CheckOption(dialog, MapSettingsControl::NoFreeSettleMode, MapSettings::OptionNoFreeSettleMode);
}

/* map type B has only one constellation: asks first when the table has more */
void ChooseMapTypeB(HWND dialog)
{
    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    mainwindow::LoadTextBuffers(0x1D, 0x1E, 0);
    if (setup.RowCount() > 1 &&
        MessageBoxA(dialog, mainwindow::MessageTextBuffer(), mainwindow::MessageCaptionBuffer(),
                    MB_YESNO | MB_ICONQUESTION) != IDYES) {
        CheckRadioButton(dialog, MapSettingsControl::MapTypeA, MapSettingsControl::MapTypeB, MapSettingsControl::MapTypeA);
        return;
    }
    mainwindow::EditedMapSettings().modeFlags |= MapSettings::ModeMapTypeB;
    while (setup.RowCount() > 1)
        setup.RemoveRow(1);
}

void HandleCommand(HWND dialog, int32_t controlId)
{
    MapSettings &settings = mainwindow::EditedMapSettings();
    switch (controlId) {
    case IDOK:
        mainwindow::ConfirmedMapSettings() = settings;
        EndDialog(dialog, 1);
        break;
    case IDCANCEL:
        EndDialog(dialog, 0);
        break;
    case MapSettingsControl::MapTypeA:
        settings.modeFlags &= ~MapSettings::ModeMapTypeB;
        break;
    case MapSettingsControl::MapTypeB:
        ChooseMapTypeB(dialog);
        break;
    case MapSettingsControl::StackAmount:
        settings.stackAmount = static_cast<int32_t>(SendMessageA(GetDlgItem(dialog, MapSettingsControl::StackAmount),
                                                                 ControlMessage::ComboBoxGetCurrentSelection, 0, 0)) + 1;
        break;
    case MapSettingsControl::ConflictMode:
        EnableWindow(GetDlgItem(dialog, MapSettingsControl::EconomyMode), TRUE);
        settings.modeFlags &= ~MapSettings::ModeCooperation;
        break;
    case MapSettingsControl::CooperationMode:
        CheckDlgButton(dialog, MapSettingsControl::EconomyMode, BST_UNCHECKED);
        EnableWindow(GetDlgItem(dialog, MapSettingsControl::EconomyMode), FALSE);
        settings.options &= ~MapSettings::OptionEconomyMode;
        settings.modeFlags |= MapSettings::ModeCooperation;
        break;
    case MapSettingsControl::EconomyMode:
        StoreOption(dialog, controlId, MapSettings::OptionEconomyMode);
        break;
    case MapSettingsControl::UnlabelledOption:
        StoreOption(dialog, controlId, MapSettings::OptionUnlabelled);
        break;
    case MapSettingsControl::ChangeAlliancesAtStart:
        StoreOption(dialog, controlId, MapSettings::OptionChangeAlliancesAtStart);
        break;
    case MapSettingsControl::NoMapPreview:
        StoreOption(dialog, controlId, MapSettings::OptionNoMapPreview);
        break;
    case MapSettingsControl::FixedPlayerCount:
        StoreOption(dialog, controlId, MapSettings::OptionFixedPlayerCount);
        break;
    case MapSettingsControl::ChangeableAtStart:
        StoreOption(dialog, controlId, MapSettings::OptionChangeableAtStart);
        break;
    default:
        break;
    }
}

} // namespace

INT_PTR WINAPI MapSettingsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM)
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

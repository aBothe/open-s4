/* ShowPartySettings.cpp - 0x40F830, see MainWindowLargeFunctions.hpp. */
#include "mainwindow/MainWindowLargeFunctions.hpp"

#include <stdio.h>

#include "ControlMessage.hpp"
#include "controls/PartySettingsControl.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "util/BoundedText.hpp"

namespace editor::mainwindow {

namespace {

constexpr uint32_t kNoValue = 0xFF;

void ShowNumber(HWND dialog, int32_t controlId, uint32_t value)
{
    if (GetDlgItemInt(dialog, controlId, nullptr, FALSE) != value)
        SetDlgItemInt(dialog, controlId, value, FALSE);
}

} // namespace

void ShowPartySettings(mapsupport::RandomMapSetup *setup, HWND dialog, int32_t slotNumber, int32_t constellationNumber)
{
    const int32_t row = constellationNumber - 1;

    ShowNumber(dialog, PartySettingsControl::StartY, setup->SlotThirdValue(slotNumber));
    ShowNumber(dialog, PartySettingsControl::StartX, setup->SlotSecondValue(slotNumber));

    uint32_t race = setup->SlotFirstValue(slotNumber);
    if (race == kNoValue)
        race = 5;
    SendMessageA(GetDlgItem(dialog, PartySettingsControl::Race), ControlMessage::ComboBoxSetCurrentSelection, race, 0);
    const uint32_t playedBy = setup->CellSecondByte(slotNumber, row);
    SendMessageA(GetDlgItem(dialog, PartySettingsControl::PlayedBy), ControlMessage::ComboBoxSetCurrentSelection, playedBy, 0);

    const uint32_t team = setup->CellFirstByte(slotNumber, row);
    if (GetDlgItemInt(dialog, PartySettingsControl::Team, nullptr, FALSE) - 1 != team)
        SetDlgItemInt(dialog, PartySettingsControl::Team, setup->CellFirstByte(slotNumber, row) + 1, FALSE);

    SendMessageA(GetDlgItem(dialog, PartySettingsControl::ComputerPlayerName), WM_SETTEXT, 0,
                 reinterpret_cast<LPARAM>(setup->SlotName(slotNumber)));
    SendMessageA(GetDlgItem(dialog, PartySettingsControl::ConstellationName), WM_SETTEXT, 0,
                 reinterpret_cast<LPARAM>(setup->RowName(row)));

    /* the title: "... slot, slot count, constellation, constellation count" */
    LoadTextBuffers(0x1C, 0, 0);
    char title[0x3C];
    const int32_t rowCount = setup->RowCount();
    util::FormatText(title, MessageTextBuffer(), slotNumber, setup->SlotCount(), constellationNumber, rowCount);

    EnableWindow(GetDlgItem(dialog, PartySettingsControl::Team), setup->CellFirstByte(slotNumber, row) != kNoValue);
    const bool raceChoosesPlayer =
        setup->CellFirstByte(slotNumber, row) != kNoValue && setup->SlotFirstValue(slotNumber) != 3;
    EnableWindow(GetDlgItem(dialog, PartySettingsControl::PlayedBy), raceChoosesPlayer);
    EnableWindow(GetDlgItem(dialog, PartySettingsControl::TeamSpin), setup->CellFirstByte(slotNumber, row) != kNoValue);

    const int32_t active = setup->CellFirstByte(slotNumber, row) != kNoValue;
    if (ShownPartyActive() != active) {
        CheckDlgButton(dialog, PartySettingsControl::DeactivatePlayer, setup->CellFirstByte(slotNumber, row) == kNoValue);
        ShownPartyActive() = setup->CellFirstByte(slotNumber, row) != kNoValue;
    }
    SetWindowTextA(dialog, title);
}

} // namespace editor::mainwindow

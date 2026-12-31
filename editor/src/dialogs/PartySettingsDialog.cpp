/* PartySettingsDialog.cpp - 0x40E7A0 (with its case blocks, which the listing splits off at 0x40F5C0 and 0x40F690), see
 * LargeDialogProcs.hpp. The dialog edits a copy of the random map setup at 0x46ACA8; OK writes it back to 0x485580. */
#include "dialogs/LargeDialogProcs.hpp"

#include <commctrl.h>

#include "ControlMessage.hpp"
#include "Original.hpp"
#include "WindowMessage.hpp"
#include "controls/PartySettingsControl.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeFunctions.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "msvc6.h"
#include "objects/ObjectEntryLog.hpp"
#include "objects/ObjectRecordList.hpp"
#include "tools/ToolEntryList6.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor::dialogs {

namespace {

constexpr uint32_t kNoValue = 0xFF;  /* a party that is not active in the constellation */
constexpr uint32_t kThirdRace = 3;   /* guess: the dark tribe; it plays by a fixed rule */
constexpr uint32_t kRaceEntryOfNoValue = 5;
constexpr int32_t kStartMargin = 10; /* the start position stays this far inside the map */
constexpr int32_t kTeamCount = 8;

/* the object's constructor and the exe's atexit, not ported */
constexpr uintptr_t kConstructSetupAddress = 0x4248A0;
constexpr uintptr_t kAtExitAddress = 0x44451C;
constexpr uintptr_t kDestroySetupAddress = 0x40F820;

using ConstructSetupFunction = void (CC_THISCALL *)(mapsupport::RandomMapSetup *);
using ExitHandler = void (CC_CDECL *)();
using AtExitFunction = int (CC_CDECL *)(ExitHandler);

/* 0x46ACA8, a static of the original function: constructed at the first call (bit 0 of the byte at 0x46CD76) */
mapsupport::RandomMapSetup &EditedSetup()
{
    mapsupport::RandomMapSetup &setup = OriginalGlobal<mapsupport::RandomMapSetup>(0x46ACA8);
    uint8_t &guard = OriginalGlobal<uint8_t>(0x46CD76);
    if ((guard & 1) == 0) {
        guard |= 1;
        Original<ConstructSetupFunction>(kConstructSetupAddress)(&setup);
        Original<AtExitFunction>(kAtExitAddress)(Original<ExitHandler>(kDestroySetupAddress));
    }
    return setup;
}

int32_t &PartyNumber() { return OriginalGlobal<int32_t>(0x456F4C); }
int32_t &ConstellationNumber() { return OriginalGlobal<int32_t>(0x456F50); }
/* the start position that the dialog was opened with (LPARAM) */
int32_t &OpenedColumn() { return OriginalGlobal<int32_t>(0x46CD84); }
int32_t &OpenedRow() { return OriginalGlobal<int32_t>(0x46B004); }

void Show(HWND dialog)
{
    mainwindow::ShowPartySettings(&EditedSetup(), dialog, PartyNumber(), ConstellationNumber());
}

void ShowMessage(HWND dialog, uint32_t textId, uint32_t captionId)
{
    mainwindow::LoadTextBuffers(textId, captionId, 0);
    MessageBoxA(dialog, mainwindow::MessageTextBuffer(), mainwindow::MessageCaptionBuffer(), MB_ICONEXCLAMATION);
}

bool Confirm(HWND dialog, uint32_t textId, uint32_t captionId)
{
    mainwindow::LoadTextBuffers(textId, captionId, 0);
    return MessageBoxA(dialog, mainwindow::MessageTextBuffer(), mainwindow::MessageCaptionBuffer(),
                       MB_YESNO | MB_ICONQUESTION) == IDYES;
}

int32_t Clamp(int32_t value, int32_t lowest, int32_t highest)
{
    if (value < lowest)
        value = lowest;
    if (value > highest)
        value = highest;
    return value;
}

/* the range 1 to count of a spin control, only set when there is more than one */
void SetSpinRange(HWND dialog, int32_t spinId, int32_t count)
{
    if (count > 1)
        SendMessageA(GetDlgItem(dialog, spinId), UDM_SETRANGE, 0, MAKELPARAM(count, 1));
}

/* the spin control is enabled when there is more than one, then gets its range */
void UpdateSpin(HWND dialog, int32_t spinId, int32_t count)
{
    EnableWindow(GetDlgItem(dialog, spinId), count > 1);
    SetSpinRange(dialog, spinId, count);
}

/* adds the three loaded texts to a combo box */
void AddLoadedTexts(HWND comboBox, uint32_t firstId, uint32_t secondId, uint32_t thirdId)
{
    mainwindow::LoadTextBuffers(firstId, secondId, thirdId);
    SendMessageA(comboBox, ControlMessage::ComboBoxAddString, 0,
                 reinterpret_cast<LPARAM>(mainwindow::MessageTextBuffer()));
    SendMessageA(comboBox, ControlMessage::ComboBoxAddString, 0,
                 reinterpret_cast<LPARAM>(mainwindow::MessageCaptionBuffer()));
    SendMessageA(comboBox, ControlMessage::ComboBoxAddString, 0, reinterpret_cast<LPARAM>(mainwindow::ThirdTextBuffer()));
}

void Initialize(HWND dialog, LPARAM startPosition)
{
    using mapsupport::RandomMapSetup;
    RandomMapSetup &setup = EditedSetup();
    setup = RandomMapSetup::Instance();

    /* the constellation controls are disabled for the second map type */
    static constexpr int32_t kConstellationControls[3] = {PartySettingsControl::ConstellationNumber,
                                                          PartySettingsControl::NewConstellation,
                                                          PartySettingsControl::DeleteConstellation};
    for (int index = 0; index < 3; ++index)
        EnableWindow(GetDlgItem(dialog, kConstellationControls[index]),
                     (mainwindow::ConfirmedMapSettings().modeFlags & mainwindow::MapSettings::ModeMapTypeB) == 0);

    PartyNumber() = mainwindow::UserSettings().activeParty; /* the party of the last OK */
    if (PartyNumber() > setup.SlotCount())
        PartyNumber() = setup.SlotCount();
    if (ConstellationNumber() > setup.RowCount())
        ConstellationNumber() = setup.RowCount();
    OpenedColumn() = LOWORD(startPosition);
    OpenedRow() = HIWORD(startPosition);

    const HWND race = GetDlgItem(dialog, PartySettingsControl::Race);
    AddLoadedTexts(race, 0x16, 0x18, 0x17);
    AddLoadedTexts(race, 0x1EC, 0x335, 0x19);
    AddLoadedTexts(GetDlgItem(dialog, PartySettingsControl::PlayedBy), 0x19, 0x1A, 0x1B);

    SendMessageA(GetDlgItem(dialog, PartySettingsControl::PartySpin), UDM_SETPOS, 0, PartyNumber() & 0xFFFF);
    SendMessageA(GetDlgItem(dialog, PartySettingsControl::ConstellationSpin), UDM_SETPOS, 0,
                 ConstellationNumber() & 0xFFFF);
    SetDlgItemInt(dialog, PartySettingsControl::PartyNumber, static_cast<UINT>(PartyNumber()), FALSE);
    SetDlgItemInt(dialog, PartySettingsControl::ConstellationNumber, static_cast<UINT>(ConstellationNumber()), FALSE);

    EnableWindow(GetDlgItem(dialog, PartySettingsControl::PartySpin), setup.SlotCount() > 1);
    EnableWindow(GetDlgItem(dialog, PartySettingsControl::ConstellationSpin), setup.RowCount() > 1);
    SetSpinRange(dialog, PartySettingsControl::PartySpin, setup.SlotCount());
    SendMessageA(GetDlgItem(dialog, PartySettingsControl::TeamSpin), UDM_SETRANGE, 0, MAKELPARAM(kTeamCount, 1));
    SetSpinRange(dialog, PartySettingsControl::ConstellationSpin, setup.RowCount());

    const int32_t row = ConstellationNumber() - 1;
    CheckDlgButton(dialog, PartySettingsControl::DeactivatePlayer,
                   setup.CellFirstByte(PartyNumber(), row) == kNoValue);
    static constexpr int32_t kActivePlayerControls[3] = {PartySettingsControl::Team, PartySettingsControl::PlayedBy,
                                                         PartySettingsControl::TeamSpin};
    for (int index = 0; index < 3; ++index)
        EnableWindow(GetDlgItem(dialog, kActivePlayerControls[index]),
                     setup.CellFirstByte(PartyNumber(), ConstellationNumber() - 1) != kNoValue);
    Show(dialog);
}

/* a click on one of the three spin controls */
void SpinClicked(HWND dialog, const NMUPDOWN &notification)
{
    if (notification.hdr.code != static_cast<UINT>(UDN_DELTAPOS))
        return;
    int32_t value = notification.iPos + notification.iDelta;
    const UINT_PTR spinId = notification.hdr.idFrom;
    if (spinId == PartySettingsControl::PartySpin) {
        value = Clamp(value, 1, EditedSetup().SlotCount());
        PartyNumber() = value;
        SetDlgItemInt(dialog, PartySettingsControl::PartyNumber, static_cast<UINT>(value), FALSE);
    }
    if (spinId == PartySettingsControl::ConstellationSpin) {
        value = Clamp(value, 1, EditedSetup().RowCount());
        SetDlgItemInt(dialog, PartySettingsControl::ConstellationNumber, static_cast<UINT>(value), FALSE);
        ConstellationNumber() = value;
    }
    if (spinId == PartySettingsControl::TeamSpin) {
        --value;
        if (value < 0)
            value = 0;
        else if (value >= kTeamCount)
            value = kTeamCount - 1;
        EditedSetup().SetCellFirstByte(PartyNumber(), ConstellationNumber() - 1, static_cast<uint8_t>(value));
        SetDlgItemInt(dialog, PartySettingsControl::Team, static_cast<UINT>(value + 1), FALSE);
    }
    Show(dialog);
}

/* OK: keeps the start positions inside the map and writes the copy back */
void Accept(HWND dialog)
{
    mapsupport::RandomMapSetup &setup = EditedSetup();
    if (!setup.CellsAreValid()) {
        ShowMessage(dialog, 0x14, 0x15);
        return;
    }
    for (int32_t party = 1; party < setup.SlotCount() + 1; ++party) {
        int32_t column = static_cast<int32_t>(setup.SlotSecondValue(party));
        if (column < kStartMargin)
            column = kStartMargin;
        if (column > mapsupport::MapWidth() - kStartMargin)
            column = mapsupport::MapWidth() - kStartMargin;
        setup.SetSlotSecondValue(party, static_cast<uint32_t>(column));

        int32_t line = static_cast<int32_t>(setup.SlotThirdValue(party));
        if (line < kStartMargin)
            line = kStartMargin;
        if (line > mapsupport::MapWidth() - kStartMargin) /* the width again, as the original does */
            line = mapsupport::MapWidth() - kStartMargin;
        setup.SetSlotThirdValue(party, static_cast<uint32_t>(line));
    }
    mainwindow::UserSettings().activeParty = PartyNumber();
    mapsupport::RandomMapSetup::Instance() = setup;
    EndDialog(dialog, 1);
}

/* a race was picked (CBN_SELENDOK) */
void RaceSelected(HWND dialog)
{
    objects::ObjectRecordList *buildings = world::BuildingList();
    if (buildings == nullptr)
        return;
    mapsupport::RandomMapSetup &setup = EditedSetup();
    const HWND race = GetDlgItem(dialog, PartySettingsControl::Race);
    /* the race of a party that already has buildings or settlers cannot change */
    if (buildings->HasRecordOfKind(PartyNumber()) || world::SettlerList()->HasValue(PartyNumber())) {
        const uint32_t selected = static_cast<uint32_t>(
            SendMessageA(GetDlgItem(dialog, PartySettingsControl::Race), ControlMessage::ComboBoxGetCurrentSelection, 0, 0));
        if (setup.SlotFirstValue(PartyNumber()) != selected) {
            ShowMessage(dialog, 0x12, 0x13);
            uint32_t value = setup.SlotFirstValue(PartyNumber());
            if (value == kNoValue)
                value = kRaceEntryOfNoValue;
            SendMessageA(GetDlgItem(dialog, PartySettingsControl::Race), ControlMessage::ComboBoxSetCurrentSelection,
                         value, 0);
            return;
        }
    }
    uint32_t selected = static_cast<uint32_t>(SendMessageA(race, ControlMessage::ComboBoxGetCurrentSelection, 0, 0));
    if (selected == kThirdRace) {
        SendMessageA(GetDlgItem(dialog, PartySettingsControl::PlayedBy), ControlMessage::ComboBoxSetCurrentSelection, 2, 0);
        setup.SetCellSecondByte(PartyNumber(), ConstellationNumber() - 1, 2);
    }
    EnableWindow(GetDlgItem(dialog, PartySettingsControl::PlayedBy), selected != kThirdRace);
    if (selected == kRaceEntryOfNoValue)
        selected = kNoValue;
    setup.SetSlotFirstValue(PartyNumber(), selected);
}

void AddParty(HWND dialog)
{
    mapsupport::RandomMapSetup &setup = EditedSetup();
    setup.AddSlot(0, 0x80, 0x80, mainwindow::CurrentNameText());
    PartyNumber() = setup.SlotCount();
    SetDlgItemInt(dialog, PartySettingsControl::PartyNumber, static_cast<UINT>(PartyNumber()), FALSE);
    Show(dialog);
    UpdateSpin(dialog, PartySettingsControl::PartySpin, setup.SlotCount());
}

/* removes the last party, with what it owns on the map */
void DeleteLastParty(HWND dialog)
{
    mapsupport::RandomMapSetup &setup = EditedSetup();
    if (setup.SlotCount() < 2) {
        ShowMessage(dialog, 0xB, 0xC);
        return;
    }
    if (!Confirm(dialog, 0x32D, 0x189))
        return;
    bool mapChanged = false;
    if (world::BuildingList()->HasRecordOfKind(PartyNumber()) || world::SettlerList()->HasValue(PartyNumber())) {
        if (!Confirm(dialog, 0xD, 0xE))
            return;
        /* the confirmed setup's last party, not the shown one, as the original does */
        const int32_t lastParty = mapsupport::RandomMapSetup::Instance().SlotCount();
        world::UndoLog()->Reset();
        world::BuildingList()->ApplyToRecordsOfKind(lastParty);
        world::UndoLog()->Reset();
        world::SettlerList()->RemoveEntriesWithValue(lastParty);
        world::UndoLog()->Reset();
        world::BuildingList()->PlaceAllRecords();
        world::UndoLog()->Reset();
        mapChanged = true;
    }
    setup.RemoveSlot(setup.SlotCount());
    if (PartyNumber() > setup.SlotCount())
        --PartyNumber();
    SetDlgItemInt(dialog, PartySettingsControl::PartyNumber, static_cast<UINT>(PartyNumber()), FALSE);
    Show(dialog);
    UpdateSpin(dialog, PartySettingsControl::PartySpin, setup.SlotCount());
    if (mapChanged)
        SendMessageA(dialog, WindowMessage::Command, IDOK, 0); /* the map changed: the setup is taken over at once */
}

/* typing into one of the two number fields: clamped to 1 to count */
void NumberEdited(HWND dialog, int32_t controlId, int32_t count, int32_t &number)
{
    if (!SendMessageA(GetDlgItem(dialog, controlId), EM_GETMODIFY, 0, 0))
        return;
    const int32_t typed = static_cast<int32_t>(GetDlgItemInt(dialog, controlId, nullptr, FALSE));
    const int32_t value = Clamp(typed, 1, count);
    if (typed != value)
        SetDlgItemInt(dialog, controlId, static_cast<UINT>(value), FALSE);
    number = value;
    Show(dialog);
}

void TeamEdited(HWND dialog)
{
    if (!SendMessageA(GetDlgItem(dialog, PartySettingsControl::Team), EM_GETMODIFY, 0, 0))
        return;
    const int32_t typed =
        static_cast<int32_t>(GetDlgItemInt(dialog, PartySettingsControl::Team, nullptr, FALSE)) - 1;
    int32_t team = typed;
    if (team < 0)
        team = 0;
    else if (team > kTeamCount && team != static_cast<int32_t>(kNoValue))
        team = kTeamCount;
    if (team != typed)
        SetDlgItemInt(dialog, PartySettingsControl::Team, static_cast<UINT>(team + 1), FALSE);
    EditedSetup().SetCellFirstByte(PartyNumber(), ConstellationNumber() - 1, static_cast<uint8_t>(team));
    Show(dialog);
}

void AddConstellation(HWND dialog)
{
    mapsupport::RandomMapSetup &setup = EditedSetup();
    setup.AddRow();
    ConstellationNumber() = setup.RowCount();
    SetDlgItemInt(dialog, PartySettingsControl::ConstellationNumber, static_cast<UINT>(ConstellationNumber()), FALSE);
    Show(dialog);
    UpdateSpin(dialog, PartySettingsControl::ConstellationSpin, setup.RowCount());
}

void DeleteShownConstellation(HWND dialog)
{
    mapsupport::RandomMapSetup &setup = EditedSetup();
    mainwindow::LoadTextBuffers(0xF, 0xC, 0);
    if (!setup.RemoveRow(ConstellationNumber() - 1))
        MessageBoxA(dialog, mainwindow::MessageTextBuffer(), mainwindow::MessageCaptionBuffer(), MB_ICONEXCLAMATION);
    if (ConstellationNumber() > setup.RowCount())
        --ConstellationNumber();
    SetDlgItemInt(dialog, PartySettingsControl::ConstellationNumber, static_cast<UINT>(ConstellationNumber()), FALSE);
    Show(dialog);
    UpdateSpin(dialog, PartySettingsControl::ConstellationSpin, setup.RowCount());
}

/* "deactivate player": the team 0xFF (shown as 256) marks an inactive party */
void DeactivateClicked(HWND dialog)
{
    if (IsDlgButtonChecked(dialog, PartySettingsControl::DeactivatePlayer) == BST_CHECKED) {
        EditedSetup().SetCellFirstByte(PartyNumber(), ConstellationNumber() - 1, static_cast<uint8_t>(kNoValue));
        SetDlgItemInt(dialog, PartySettingsControl::Team, kNoValue + 1, FALSE);
    } else if (GetDlgItemInt(dialog, PartySettingsControl::Team, nullptr, FALSE) - 1 == kNoValue) {
        SetDlgItemInt(dialog, PartySettingsControl::Team, 1, FALSE);
        EditedSetup().SetCellFirstByte(PartyNumber(), ConstellationNumber() - 1, 0);
    }
    Show(dialog);
}

void Command(HWND dialog, WPARAM wParam)
{
    char name[36];
    switch (LOWORD(wParam)) {
    case IDOK:
        Accept(dialog);
        break;
    case IDCANCEL:
        EndDialog(dialog, 0);
        break;
    case PartySettingsControl::Race:
        if (HIWORD(wParam) == CBN_SELENDOK)
            RaceSelected(dialog);
        break;
    case PartySettingsControl::OpenedPosition:
        SetDlgItemInt(dialog, PartySettingsControl::StartX, static_cast<UINT>(OpenedColumn()), FALSE);
        SetDlgItemInt(dialog, PartySettingsControl::StartY, static_cast<UINT>(OpenedRow()), FALSE);
        break;
    case PartySettingsControl::NewParty:
        AddParty(dialog);
        break;
    case PartySettingsControl::DeleteParty:
        DeleteLastParty(dialog);
        break;
    case PartySettingsControl::PartyNumber:
        NumberEdited(dialog, PartySettingsControl::PartyNumber, EditedSetup().SlotCount(), PartyNumber());
        break;
    case PartySettingsControl::StartX:
        EditedSetup().SetSlotSecondValue(PartyNumber(),
                                         GetDlgItemInt(dialog, PartySettingsControl::StartX, nullptr, FALSE));
        break;
    case PartySettingsControl::StartY:
        EditedSetup().SetSlotThirdValue(PartyNumber(),
                                        GetDlgItemInt(dialog, PartySettingsControl::StartY, nullptr, FALSE));
        break;
    case PartySettingsControl::ComputerPlayerName:
        SendMessageA(GetDlgItem(dialog, PartySettingsControl::ComputerPlayerName), WM_GETTEXT, 33,
                     reinterpret_cast<LPARAM>(name));
        EditedSetup().SetSlotName(PartyNumber(), name);
        break;
    case PartySettingsControl::PlayedBy: {
        const LRESULT selected = SendMessageA(GetDlgItem(dialog, PartySettingsControl::PlayedBy),
                                              ControlMessage::ComboBoxGetCurrentSelection, 0, 0);
        EditedSetup().SetCellSecondByte(PartyNumber(), ConstellationNumber() - 1, static_cast<uint8_t>(selected));
        break;
    }
    case PartySettingsControl::Team:
        TeamEdited(dialog);
        break;
    case PartySettingsControl::ConstellationNumber:
        NumberEdited(dialog, PartySettingsControl::ConstellationNumber, EditedSetup().RowCount(), ConstellationNumber());
        break;
    case PartySettingsControl::NewConstellation:
        AddConstellation(dialog);
        break;
    case PartySettingsControl::DeleteConstellation:
        DeleteShownConstellation(dialog);
        break;
    case PartySettingsControl::ConstellationName:
        SendMessageA(GetDlgItem(dialog, PartySettingsControl::ConstellationName), WM_GETTEXT, 33,
                     reinterpret_cast<LPARAM>(name));
        EditedSetup().SetRowName(ConstellationNumber() - 1, name);
        break;
    case PartySettingsControl::DeactivatePlayer:
        DeactivateClicked(dialog);
        break;
    default:
        break;
    }
}

} // namespace

INT_PTR WINAPI PartySettingsDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    EditedSetup(); /* the original constructs it before it looks at the message */
    switch (message) {
    case WM_CLOSE:
        EndDialog(dialog, 0);
        return 1;
    case WindowMessage::Notify:
        SpinClicked(dialog, *reinterpret_cast<const NMUPDOWN *>(lParam));
        return 1;
    case WindowMessage::InitDialog:
        Initialize(dialog, lParam);
        return 1;
    case WindowMessage::Command:
        Command(dialog, wParam);
        return 1;
    default:
        return 0;
    }
}

} // namespace editor::dialogs

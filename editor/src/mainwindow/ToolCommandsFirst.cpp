/* ToolCommandsFirst.cpp - the WM_COMMAND cases 0x9C68, 0x9C71, 0x9C72, 0x9C76 and 0x9C9B of 0x4086C0 (see
 * ToolCommandsFirst.hpp). */
#include "mainwindow/ToolCommandsFirst.hpp"

#include <string.h>

#include "ControlMessage.hpp"
#include "Original.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "controls/ToolSettingsControl.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "dialogs/EditorDialogMessages.hpp"
#include "dialogs/EditorDialogProcs.hpp"
#include "dialogs/LargeDialogProcs.hpp"
#include "editing/EditingClosestMapPoint.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/RandomMapKeyParameters.hpp"
#include "mainwindow/ViewAndFileCommandGlobals.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "objects/ObjectRecordList.hpp"
#include "tools/MapViewRedraw.hpp"
#include "views/RandomMapGeneration.hpp"
#include "views/RandomMapParameters.hpp"
#include "world/CellVariants.hpp"
#include "world/HillTool.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor::mainwindow {

namespace {

/* 0x46CED0: 1 while the party settings run (guess: the command is busy) */
int32_t &PartySettingsRunning() { return OriginalGlobal<int32_t>(0x46CED0); }

/* 0x46C8D4: the chosen player of the party settings (guess; the cursor check reads it too) */
int32_t &ChosenPlayer() { return OriginalGlobal<int32_t>(0x46C8D4); }

/* 0x46C914, 0x46C918, 0x46C91C and 0x46C920: four dwords that keep values of the random map settings between two runs
 * (guess). Index 0 is 0x46C914, 1 is 0x46C918, 2 is 0x46C91C, 3 is 0x46C920. */
int32_t (&StoredRandomMapValues())[4] { return OriginalGlobal<int32_t[4]>(0x46C914); }

/* 0x46CB30: a byte kept with the stored random map values (guess: the landscape only setting) */
uint8_t &StoredRandomMapLandscapeOnly() { return OriginalGlobal<uint8_t>(0x46CB30); }

/* the end that several cases share (0x40AB13 and 0x40A5EF in the listing): redraw the map, invalidate the client area */
void RedrawAndInvalidate(HWND window)
{
    tools::MapViewRedraw::Redraw(CursorColumn(), CursorRow());
    application::InvalidateClientArea(window);
}

/* the end of the random map (0x40A6E0, entered from 0x40A725 and 0x40A621): redraw and invalidate, then mark the map as
 * changed */
void RedrawChangedMap(HWND window)
{
    RedrawAndInvalidate(window);
    dialogs::ConfirmationEnabled() = 1;
}

/* 0x40A855 and 0x40A6D0: the minimap is refreshed when the engine exists */
void RefreshMiniMap()
{
    if (GfxEngineObject() != nullptr)
        ForceMiniMapRefresh(GfxEngineObject());
}

/* LoadCursorA(0, IDC_WAIT) and SetCursor (0x40A6A0, 0x40A814); returns the cursor that was shown before */
HCURSOR ShowWaitCursor()
{
    return SetCursor(LoadCursorA(nullptr, IDC_WAIT));
}

/* 0x40A929, command 0x9C68: the parties and constellations of the map, dialog 127 (0x40E7A0). LPARAM: the map position
 * that the settings start with, the closest point of the engine to the centre of the client area, clamped to the map. */
void PartySettingsCommand(HWND window)
{
    if (PartySettingsRunning() != 0 || CommandDialogOpen() != 0)
        return; /* the original returns at once (0x40C765) */

    PartySettingsRunning() = 1;
    CommandDialogOpen() = 1;

    RECT client{};
    GetClientRect(window, &client);
    int32_t pointX = 0; /* the engine writes them only when it has a point; the original reads them uninitialised */
    int32_t pointY = 0;
    editing::S4R_ClosestGfxMapPoint(client.right / 2, client.bottom / 2, &pointX, &pointY);
    if (pointX < 0)
        pointX = 0;
    if (pointY < 0)
        pointY = 0;
    if (pointX > mapsupport::MapWidth())
        pointX = mapsupport::MapWidth();
    if (pointY > mapsupport::MapWidth())
        pointY = mapsupport::MapWidth();
    const LPARAM position = (pointY << 16) + pointX;

    const INT_PTR confirmed = DialogBoxParamA(LanguageModule(), MAKEINTRESOURCEA(0x7F), window,
                                              dialogs::PartySettingsDialogProc, position);
    if (confirmed != 0) {
        dialogs::ConfirmationEnabled() = 1;
        RedrawRequested() = 1;
        mapsupport::RandomMapSetup::StampSlotsIntoMinimap(); /* 0x4245B0 */
    }

    const HWND settingsWindow = ToolSettingsWindow();
    if (settingsWindow != nullptr) {
        SetDlgItemInt(settingsWindow, ToolSettingsControl::ActiveParty, static_cast<UINT>(ChosenPlayer()), FALSE);
        EnableWindow(GetDlgItem(settingsWindow, ToolSettingsControl::ActivePartySpin),
                     mapsupport::RandomMapSetup::Instance().SlotCount() > 1);
        EnableWindow(GetDlgItem(settingsWindow, ToolSettingsControl::ActiveParty),
                     mapsupport::RandomMapSetup::Instance().SlotCount() > 1);
        if (mapsupport::RandomMapSetup::Instance().SlotCount() > 1) {
            const int32_t count = mapsupport::RandomMapSetup::Instance().SlotCount();
            SendMessageA(GetDlgItem(settingsWindow, ToolSettingsControl::ActivePartySpin),
                         ControlMessage::UpDownSetRange, 0, MAKELPARAM(count, 1));
        }
        if (ChosenPlayer() > mapsupport::RandomMapSetup::Instance().SlotCount()) {
            ChosenPlayer() = mapsupport::RandomMapSetup::Instance().SlotCount();
            SetDlgItemInt(settingsWindow, ToolSettingsControl::ActiveParty, static_cast<UINT>(ChosenPlayer()), FALSE);
        }
        RECT colourRect{};
        GetClientRect(GetDlgItem(settingsWindow, ToolSettingsControl::PartyColor), &colourRect);
        InvalidateRect(settingsWindow, &colourRect, TRUE);
    }

    PartySettingsRunning() = 0;
    RedrawAndInvalidate(window);
    CommandDialogOpen() = 0;
}

/* 0x40A531, commands 0x9C71 and 0x9C72: asks Yes/No (text 4, caption 5), and on Yes resets the undo log after 0x41FB50
 * (its argument is 1 for every command but 0x9C71; guess: whether the change is kept). */
void ConfirmAndResetCommand(HWND window, uint32_t command)
{
    CommandDialogOpen() = 1;
    LoadTextBuffers(4, 5, 0);
    if (MessageBoxA(window, MessageTextBuffer(), MessageCaptionBuffer(), MB_YESNO | MB_ICONQUESTION) == IDYES) {
        world::CellVariants::Assign(static_cast<int32_t>(command != 0x9C71));
        world::UndoLog()->Reset(); /* 0x4170F0 */
        RedrawAndInvalidate(window);
    }
    CommandDialogOpen() = 0;
}

/* 0x40A621, command 0x9C76: the dialog 140 (0x410080, the editor's settings). Without the message box of the records, the
 * dialog runs, then the hills of 0x41FD30 are called with four values of -1 (guess: an empty area) under the wait cursor. */
void SettingsCommand(HWND window)
{
    CommandDialogOpen() = 1;
    if (world::BuildingList()->HasRecordOfKind(-1)) {
        LoadTextBuffers(6, 0x189, 0);
        MessageBoxA(window, MessageTextBuffer(), MessageCaptionBuffer(), MB_ICONWARNING);
        CommandDialogOpen() = 0;
        return;
    }

    const INT_PTR confirmed = DialogBoxParamA(LanguageModule(), MAKEINTRESOURCEA(0x8C), window,
                                              dialogs::SettingsDialogProc, 0);
    if (confirmed == 0) {
        CommandDialogOpen() = 0;
        return;
    }

    const HCURSOR previousCursor = ShowWaitCursor();
    world::HillTool::ApplyInRectangle(-1, -1, -1, -1);
    SetCursor(previousCursor);
    RefreshMiniMap();
    RedrawChangedMap(window);
    CommandDialogOpen() = 0;
}

/* 0x40A725, command 0x9C9B: the random map. The record of dialog 265 (0x407220) is the 0xB8-byte RandomMapKeyParameters
 * on the stack: the size in the first dword, the stored values copied in, and back out after the dialog. */
void RandomMapCommand(HWND window)
{
    RandomMapKeyParameters parameters{};
    auto &stored = StoredRandomMapValues();
    parameters.unknown0x00 = sizeof(parameters);
    parameters.landMassPercent = stored[0];                    /* 0x46C914 */
    parameters.mirroring = stored[1];                          /* 0x46C918 */
    parameters.resources = stored[2];                          /* 0x46C91C */
    parameters.seed = stored[3];                               /* 0x46C920 */
    parameters.landscapeOnly = StoredRandomMapLandscapeOnly(); /* 0x46CB30 */

    CommandDialogOpen() = 1;
    if (dialogs::ConfirmWithYesNoCancel(window) == 0) {
        CommandDialogOpen() = 0;
        return;
    }
    const INT_PTR accepted = DialogBoxParamA(LanguageModule(), MAKEINTRESOURCEA(0x109), window,
                                             dialogs::RandomMapDialogProc, reinterpret_cast<LPARAM>(&parameters));
    if (accepted == 0) {
        CommandDialogOpen() = 0;
        return;
    }

    stored[0] = parameters.landMassPercent;
    stored[1] = parameters.mirroring;
    stored[2] = parameters.resources;
    stored[3] = parameters.seed;
    StoredRandomMapLandscapeOnly() = parameters.landscapeOnly;
    parameters.mirroring = 0; /* the original clears this field after it has stored it */

    const HCURSOR previousCursor = ShowWaitCursor();
    views::RandomMapParameters generation{};
    static_assert(sizeof(generation) == sizeof(parameters), "the random map record is passed by value");
    memcpy(&generation, &parameters, sizeof(parameters));
    views::S4R_GenerateRandomMap(generation); /* 0x424490; its result is not read */
    SetCursor(previousCursor);
    RefreshMiniMap();
    RedrawChangedMap(window);
    CommandDialogOpen() = 0;
}

} // namespace

bool HandleToolCommandFirst(HWND window, uint32_t command, LPARAM lParam)
{
    (void)lParam; /* none of these cases reads it */
    switch (command) {
    case 0x9C68: /* 0x40A929 */
        PartySettingsCommand(window);
        return true;
    case 0x9C71: /* 0x40A531 */
    case 0x9C72: /* 0x40A531 */
        ConfirmAndResetCommand(window, command);
        return true;
    case 0x9C76: /* 0x40A621 */
        SettingsCommand(window);
        return true;
    case 0x9C9B: /* 0x40A725 */
        RandomMapCommand(window);
        return true;
    default:
        return false;
    }
}

} // namespace editor::mainwindow

/* ViewAndFileCommands_Map.cpp - open, save as and check of the map (see ViewAndFileCommands.hpp). Still the original's:
 * 0x420480 (builds the report of the map check) and 0x4107E0 (saves the map). */
#include "mainwindow/ViewAndFileCommands.hpp"

#include <commctrl.h>
#include <string.h>

#include "ControlMessage.hpp"
#include "Original.hpp"
#include "UnwindGuard.hpp"
#include "WindowMessage.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "application/EditorApplicationGlobals.hpp"
#include "controls/ToolSettingsControl.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "dialogs/EditorDialogMessages.hpp"
#include "dialogs/EditorTextDialogProcs.hpp"
#include "editing/EditingClosestMapPoint.hpp"
#include "gfx/GfxRenderGlobals.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/ObjectRecordTableEntry.hpp"
#include "mainwindow/ViewAndFileCommandGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "msvc6_string.h"
#include "objects/CursorCheck.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "tools/MapViewRedraw.hpp"
#include "views/MapFileDialogs.hpp"
#include "world/MapFile.hpp"
#include "world/MapLoadResult.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor::mainwindow {

namespace {

constexpr int32_t kNoStatusBarPosition = 30000;

HCURSOR ShowWaitCursor() { return SetCursor(LoadCursorA(nullptr, MAKEINTRESOURCEA(32514) /* IDC_WAIT */)); }

/* the title of the main window: "<class name> - [<path>]"; inlined twice (0x409DC2 and 0x40A197) */
void SetMapWindowTitle(HWND window)
{
    char title[0x208];
    strcpy(title, application::FirstWindowClassName());
    strcat(title, " - [");
    strcat(title, UserSettings().mapFileName);
    strcat(title, "]");
    SetWindowTextA(GetParent(window), title);
}

/* the party controls of the tool settings window after a load (0x409EE5 - 0x409FD6) */
void UpdatePartyControls()
{
    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    const BOOL severalForSpin = setup.SlotCount() > 1;
    EnableWindow(GetDlgItem(ToolSettingsWindow(), ToolSettingsControl::ActivePartySpin), severalForSpin);
    const BOOL severalForEdit = setup.SlotCount() > 1;
    EnableWindow(GetDlgItem(ToolSettingsWindow(), ToolSettingsControl::ActiveParty), severalForEdit);
    if (setup.SlotCount() > 1) {
        const LPARAM range = static_cast<LPARAM>((static_cast<uint32_t>(setup.SlotCount()) & 0xFFFF) | 0x10000);
        SendMessageA(GetDlgItem(ToolSettingsWindow(), ToolSettingsControl::ActivePartySpin),
                     ControlMessage::UpDownSetRange, 0, range);
    }
    if (UserSettings().activeParty > setup.SlotCount())
        UserSettings().activeParty = setup.SlotCount();
    SetDlgItemInt(ToolSettingsWindow(), ToolSettingsControl::ActiveParty,
                  static_cast<UINT>(UserSettings().activeParty), FALSE);
    /* the colour field's client rectangle is invalidated in the tool settings window itself */
    RECT colorRectangle;
    GetClientRect(GetDlgItem(ToolSettingsWindow(), ToolSettingsControl::PartyColor), &colorRectangle);
    InvalidateRect(ToolSettingsWindow(), &colorRectangle, TRUE);
}

/* 0x409D60 - 0x40A098: what follows a successful load */
void ShowLoadedMap(HWND window, int32_t mapWidth, LPARAM lParam)
{
    strcpy(UserSettings().mapFileName, PendingMapPath());
    MSG mouseMessage;
    while (PeekMessageA(&mouseMessage, window, WM_MOUSEFIRST, WM_MBUTTONDBLCLK, PM_REMOVE)) {
    }

    mapsupport::RandomMapSetup &setup = mapsupport::RandomMapSetup::Instance();
    const uint32_t thirdValue = setup.SlotThirdValue(1);
    const uint32_t secondValue = setup.SlotSecondValue(1);
    application::CenterViewOnMapIndices(static_cast<int32_t>(secondValue), static_cast<int32_t>(thirdValue));
    SetMapWindowTitle(window);

    MapHasFileName() = 1;
    dialogs::UpdateStatusBarParts(StatusBarWindow(), mapWidth, kNoStatusBarPosition, kNoStatusBarPosition, nullptr);
    dialogs::ConfirmationEnabled() = 0;
    world::UndoLog()->Reset();

    if (ToolSettingsWindow() != nullptr)
        UpdatePartyControls();

    if (GfxEngineObject() != nullptr)
        ForceMiniMapRefresh(GfxEngineObject());
    tools::MapViewRedraw::Redraw(CursorColumn(), CursorRow());

    POINT mouse;
    GetCursorPos(&mouse);
    ScreenToClient(window, &mouse);
    MouseClientX() = mouse.x;
    MouseClientY() = mouse.y;
    objects::CursorCheck::RecreatePicture(window);

    /* bug of the original kept: the position comes from the command's lParam, not from the mouse.
     * Without an engine nothing is written; the original then uses uninitialised values, here 0 */
    int32_t column = 0;
    int32_t row = 0;
    editing::S4R_ClosestGfxMapPoint(LOWORD(lParam), HIWORD(lParam), &column, &row);
    const ObjectRecordTableEntry *records = &OriginalGlobal<ObjectRecordTableEntry>(0x44F0C0);
    const ObjectRecordTableEntry &selected = records[static_cast<int16_t>(UserSettings().selectedTool)];
    if (objects::CursorCheck::Show(column, row, selected.category) != 0)
        WindowSizeChanged() = 1;
}

/* 0x409CE0 - 0x409D5B */
void ShowLoadError(HWND window, int32_t result)
{
    uint32_t textId;
    switch (result) {
    case world::kMapChecksumWrong: textId = 0x18E; break;
    case world::kMapOutOfMemory: textId = 0x18F; break;
    case world::kMapWrongVersion: textId = 0x191; break;
    case world::kMapNotOpened: textId = 0x192; break;
    case world::kMapNotEditable: textId = 0x193; break;
    default: textId = 0x190; break; /* kMapDamaged and any other */
    }
    LoadTextBuffers(textId, 8, 0);
    MessageBoxA(window, MessageTextBuffer(), MessageCaptionBuffer(), MB_ICONHAND);
    SendMessageA(window, WindowMessage::Command, static_cast<WPARAM>(ViewAndFileCommand::NewMapAfterLoadError), 0);
}

} // namespace

void OpenMapCommand(HWND window, bool askForFile, LPARAM lParam)
{
    CommandDialogOpen() = 1;
    if (!dialogs::ConfirmWithYesNoCancel(window)) {
        CommandDialogOpen() = 0;
        return;
    }
    if (askForFile) {
        if (!views::S4R_ShowOpenMapDialog(UserSettings().mapFileName, window, LanguageModule(), "edm", 1)) {
            CommandDialogOpen() = 0;
            return;
        }
        strcpy(PendingMapPath(), UserSettings().mapFileName);
    }

    const HCURSOR previousCursor = ShowWaitCursor();
    int32_t mapWidth = 0; /* not initialised by the original; Load writes it with the cell chunk */
    const int32_t result = world::MapFile::Load(PendingMapPath(), &mapWidth);
    if (result > 0)
        ShowLoadError(window, result);
    else
        ShowLoadedMap(window, mapWidth, lParam);

    /* 0x40A09D: victory conditions need one of the two map modes */
    const bool hasMapMode =
        (ConfirmedMapSettings().modeFlags & (MapSettings::ModeMapTypeB | MapSettings::ModeCooperation)) != 0;
    EnableMenuItem(GetMenu(GetParent(window)), static_cast<UINT>(ViewAndFileCommand::VictoryConditions),
                   hasMapMode ? MF_ENABLED : MF_GRAYED);
    SetCursor(previousCursor);
    if (gfx::GfxInhibited() != 0)
        SendMessageA(SaveCommandWindow(), WindowMessage::Command, static_cast<WPARAM>(ViewAndFileCommand::SaveMap), 0);
    CommandDialogOpen() = 0;
}

void SaveMapAsCommand(HWND window)
{
    CommandDialogOpen() = 1;
    if (!views::S4R_ShowSaveMapDialog(UserSettings().mapFileName, window, LanguageModule(), "edm", 1)) {
        CommandDialogOpen() = 0;
        return;
    }
    const HCURSOR previousCursor = ShowWaitCursor();
    /* 0x4107E0 (cdecl, four arguments: the path, the window, 0, 0; returns eax, 0 on failure): saves the map */
    const int32_t saved = Original<int32_t(__cdecl *)(const char *, HWND, int32_t, int32_t)>(0x4107E0)(
        UserSettings().mapFileName, window, 0, 0);
    if (saved == 0) {
        LoadTextBuffers(9, 2, 0);
        MessageBoxA(window, MessageTextBuffer(), MessageCaptionBuffer(), MB_ICONHAND);
    } else {
        SetMapWindowTitle(window);
        MapHasFileName() = 1;
        dialogs::ConfirmationEnabled() = 0;
        world::UndoLog()->Reset();
    }
    SetCursor(previousCursor);
    CommandDialogOpen() = 0;
}

void CheckMapCommand(HWND window)
{
    CommandDialogOpen() = 1;
    msvc6::MsvcString report;
    report.Init(CurrentNameText()); /* 0x463788, an empty string */
    msvc6::UnwindGuard releaseReport([&] { report.Free(); });

    const HCURSOR previousCursor = ShowWaitCursor();
    /* 0x420480 (cdecl, two arguments: the std::string that gets the text, 0; ret; guess: the report of the map check) */
    Original<void(__cdecl *)(msvc6::MsvcString *, int32_t)>(0x420480)(&report, 0);
    SetCursor(previousCursor);

    /* dialog 241; its procedure reads the string's buffer pointer at +4 */
    DialogBoxParamA(LanguageModule(), MAKEINTRESOURCEA(0xF1), window, dialogs::EditTextDialogProc,
                    reinterpret_cast<LPARAM>(&report));
    CommandDialogOpen() = 0;
}

} // namespace editor::mainwindow

/* RandomMapCommands.cpp - the WM_COMMAND cases 0x6A, 0x9C54 and 0x9C9F of 0x4086C0 (see RandomMapCommands.hpp). The block is
 * 0x40B175 to 0x40B942 of the listing 0040b0c0.asm; the addresses in the comments are the original's. The original keeps
 * its values in the procedure's frame (E below); the names here are the values of those slots. */
#include "mainwindow/RandomMapCommands.hpp"

#include <stdio.h>
#include <string.h>

#include "ControlMessage.hpp"
#include "WindowMessage.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "application/EditorApplicationGlobals.hpp"
#include "controls/ToolSettingsControl.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "dialogs/EditorDialogMessages.hpp"
#include "dialogs/EditorDialogProcs.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/MapSettings.hpp"
#include "mainwindow/RandomMapKeyParameters.hpp"
#include "mainwindow/ViewAndFileCommand.hpp"
#include "mainwindow/ViewAndFileCommandGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/CursorCheck.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "views/MapViewGlobals.hpp"
#include "views/RandomMapGeneration.hpp"
#include "views/RandomMapParameters.hpp"
#include "world/MapGrids.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor::mainwindow {

namespace {

/* the command ids of the block (ebx in the listing) */
constexpr uint32_t kCommandNewMapAfterLoadError = static_cast<uint32_t>(ViewAndFileCommand::NewMapAfterLoadError); /* 0x6A */
constexpr uint32_t kCommandListChoice = 0x9C54;      /* 0x40B1B7: the list dialog 0x79 (0x410430) */
constexpr uint32_t kCommandRandomMapKey = 0x9C9F;    /* 0x40B26A: the random map key dialog 0x10B (0x4085B0) */

/* the dialog templates (RT_DIALOG ids of LngSat01.dll) */
constexpr int32_t kListChoiceDialog = 0x79;
constexpr int32_t kRandomMapKeyDialog = 0x10B;

/* 0x100: the map value of NewMapAfterLoadError, and of a random map key until the key is decoded (0x40B286, 0x40B226) */
constexpr int32_t kDefaultMapValue = 0x100;
/* 0x7530 (30000): the second and third arguments of 0x410560 (the status bar) */
constexpr int32_t kStatusBarLimit = 30000;
/* the key: eight characters, and the largest seed (999999, 0x40B3F9) */
constexpr int32_t kKeyCharacterCount = 8;
constexpr int32_t kKeySeedMaximum = 999999;
/* the key text buffer: the dialog gives at most 30 characters and the terminating zero (0x4085B0, kNameMaximumLength) */
constexpr size_t kKeyTextCapacity = 0x20;
/* the title: the window class name, " - [", the loaded text and "]" (0x40B532 to 0x40B5FD); the original's buffer size is
 * not known, this one is large enough for the resources of the editor */
constexpr size_t kTitleCapacity = 0x1000;

/* 0x2010: MB_TASKMODAL | MB_ICONERROR of the error message boxes */
constexpr UINT kErrorMessageFlags = MB_ICONERROR | MB_TASKMODAL;

/* the menu items of the marks (0x9C70) and of the victory conditions (0x9C7E, ViewAndFileCommand::VictoryConditions) */
constexpr UINT kMenuMarks = 0x9C70;

/* 0x46C8D4: the chosen player of the party settings (guess: the same global as WorldBrushSupport.hpp SelectedParty) */
int32_t &ChosenPlayer() { return OriginalGlobal<int32_t>(0x46C8D4); }

/* 0x40B1D9 to 0x40B1EC: the wait cursor (LoadCursorA with IDC_WAIT, 0x7F02); returns the cursor it replaces */
HCURSOR ShowWaitCursor()
{
    return SetCursor(LoadCursorA(nullptr, MAKEINTRESOURCEA(0x7F02)));
}

/* 0x40B23C to 0x40B4E1 (the first decode) and 0x40B686 to 0x40B7D0 (the second one that fills the record). The text is
 * upper-cased (_strupr). Each of the first eight characters gives a digit: the character minus '0' when it is below 'A',
 * else minus 'A' plus 10 (the original adds 0xD0 or 0xC9 to the byte, the result is sign-extended from its eight bits).
 * Digit k is shifted left by 5 * k bits and added in 64 bits. Then the settings are read from the sum:
 *   bits 0 to 2: slot count (1 to 8), bits 3 to 4: resources (5, 10, 15 or 20), bits 5 to 8: map width (256 to 1216 in
 *   steps of 64), bits 9 to 10: mirror code, bits 11 to 14: land mass percent (10 to 160 in steps of 10), bits 15 to 34:
 *   seed.
 * The key is valid when every setting is in range, the eighth character is '0' and the resources are at most 15, the
 * map width is 256 to 1024, the land mass is 10 to 90 and the seed at most 999999. The record is written only when the
 * key is valid. */
bool DecodeRandomMapKey(char *text, RandomMapKeyParameters &parameters)
{
    _strupr(text);
    uint64_t packedKey = 0;
    for (int32_t index = 0; index < kKeyCharacterCount; ++index) {
        const int8_t character = static_cast<int8_t>(text[index]);
        const int8_t characterValue = static_cast<int8_t>(character < 0x41 ? character + 0xD0 : character + 0xC9);
        packedKey += static_cast<uint64_t>(static_cast<int64_t>(characterValue)) << (5 * index);
    }

    const int32_t slotCount = static_cast<int32_t>((packedKey & 7) + 1);                         /* 0x40B2BB */
    const int32_t resources = static_cast<int32_t>(5 * (((packedKey >> 3) & 3) + 1));           /* 0x40B2CF */
    const int32_t mapWidth = static_cast<int32_t>((((packedKey >> 5) & 0xF) + 4) << 6);        /* 0x40B2E1 */
    const int32_t mirrorCode = static_cast<int32_t>((packedKey >> 9) & 3);                      /* 0x40B309 */
    const int32_t landMassPercent = static_cast<int32_t>(10 * (((packedKey >> 11) & 0xF) + 1)); /* 0x40B31F */
    const int32_t seed = static_cast<int32_t>((packedKey >> 15) & 0xFFFFF);                     /* 0x40B341 */

    const bool valid = text[7] == '0' /* 0x40B410: the eighth character */
                       && slotCount >= 1 && slotCount <= 8
                       && resources >= 1 && resources <= 15
                       && (mapWidth & 0x8000003F) == 0 && mapWidth >= 0x100 && mapWidth <= 0x400
                       && mirrorCode >= 0 && mirrorCode <= 3
                       && landMassPercent % 10 == 0 && landMassPercent >= 10 && landMassPercent <= 90
                       && seed >= 0 && seed <= kKeySeedMaximum;
    if (!valid)
        return false;

    /* 0x40B6B2 (the size of the record), 0x40B6C3 to 0x40B7A5 (the settings); the rest stays zero */
    parameters = RandomMapKeyParameters{};
    parameters.unknown0x00 = 0xB8;
    parameters.seed = seed;
    parameters.mapWidth = mapWidth;
    parameters.landMassPercent = landMassPercent;
    parameters.resources = resources;
    parameters.mirrorCode = mirrorCode;
    parameters.slotCount = slotCount;
    return true;
}

/* 0x40B532 to 0x40B608: the window title, the window class name (0x46AC84), " - [", the text of the string 3 (LoadTextBuffers
 * with 3, which fills 0x46B014) and "]", set on the parent of the window */
void SetTitleOfParent(HWND window)
{
    LoadTextBuffers(3, 0, 0); /* 0x40B590 */
    char title[kTitleCapacity];
    _snprintf(title, sizeof(title) - 1, "%s - [%s]", application::FirstWindowClassName(), MessageTextBuffer());
    title[sizeof(title) - 1] = '\0';
    SetWindowTextA(GetParent(window), title);
}

/* 0x40B7F3 to 0x40B8FB: the tool settings window (dialog 128) follows the number of players */
void UpdateToolSettingsWindow()
{
    const HWND toolSettings = ToolSettingsWindow();
    if (toolSettings == nullptr)
        return;
    const int32_t slotCount = mapsupport::RandomMapSetup::Instance().SlotCount();
    EnableWindow(GetDlgItem(toolSettings, ToolSettingsControl::ActivePartySpin), slotCount > 1);
    EnableWindow(GetDlgItem(toolSettings, ToolSettingsControl::ActiveParty), slotCount > 1);
    if (slotCount > 1) {
        SendMessageA(GetDlgItem(toolSettings, ToolSettingsControl::ActivePartySpin),
                     static_cast<UINT>(ControlMessage::UpDownSetRange), 0, MAKELPARAM(slotCount, 1));
    }
    /* the chosen player is kept at most at the number of players (0x40B893 to 0x40B8B9) */
    int32_t shownPlayer = ChosenPlayer();
    if (shownPlayer > slotCount) {
        ChosenPlayer() = slotCount;
        shownPlayer = slotCount;
    }
    SetDlgItemInt(toolSettings, ToolSettingsControl::ActiveParty, static_cast<UINT>(shownPlayer), FALSE);
    RECT colorRectangle{};
    GetClientRect(GetDlgItem(toolSettings, ToolSettingsControl::PartyColor), &colorRectangle);
    InvalidateRect(toolSettings, &colorRectangle, TRUE);
}

/* 0x40B175 to 0x40B942 without the entry (the caller set the command's flag and asked for the confirmation). Each return
 * here is a jump to 0x40B942 (the procedure's end), which the caller does in every case. */
void RunRandomMapCommand(HWND window, uint32_t command)
{
    /* the value of the map: the map width of 0x41B790, the status bar and the centre of the view (0x40B226, 0x40B4E1) */
    int32_t mapValue = kDefaultMapValue;
    char keyText[kKeyTextCapacity] = {}; /* 0x40B222: the key of the dialog 0x10B; the original does not clear it (guess) */

    if (command == kCommandNewMapAfterLoadError) {
        mapValue = kDefaultMapValue; /* 0x40B286: no dialog */
    } else if (command == kCommandRandomMapKey) {
        const INT_PTR accepted = DialogBoxParamA(LanguageModule(), MAKEINTRESOURCEA(kRandomMapKeyDialog), window,
                                                 RandomMapKeyDialogProc, reinterpret_cast<LPARAM>(keyText));
        if (accepted <= 0)
            return; /* 0x40B1CD: jle to 0x40B942 */
        mapValue = kDefaultMapValue;
    } else {
        const INT_PTR chosen = DialogBoxParamA(LanguageModule(), MAKEINTRESOURCEA(kListChoiceDialog), window,
                                               dialogs::ListChoiceDialogProc, 0);
        if (chosen <= 0)
            return; /* 0x40B1CD: jle to 0x40B942 */
        mapValue = static_cast<int32_t>(chosen);
    }

    /* 0x40B1D9 to 0x40B21C: the wait cursor, the grids of the old map are released (0x41BAA0), the marks are unchecked */
    const HCURSOR previousCursor = ShowWaitCursor();
    world::MapGrids::Release();
    views::ViewMarksShown() = 0;
    CheckMenuItem(GetMenu(GetParent(window)), kMenuMarks, MF_UNCHECKED);

    /* 0x40B222 to 0x40B4E1: the key is decoded and a message box shows an invalid one. An invalid key falls back to the
     * allocation with the map value 0x100 and without the random map (the command is no longer 0x9C9F). */
    RandomMapKeyParameters keyParameters{};
    bool keyAccepted = false;
    if (command == kCommandRandomMapKey) {
        if (DecodeRandomMapKey(keyText, keyParameters)) {
            keyAccepted = true;
            mapValue = keyParameters.mapWidth; /* 0x40B4E1: the map width of the key */
        } else {
            LoadTextBuffers(0x32F, 2, 0); /* 0x40B41F */
            MessageBoxA(window, MessageTextBuffer(), MessageCaptionBuffer(), kErrorMessageFlags);
        }
    }

    /* 0x40B4EC to 0x40B4F9: the map grids of the value. Zero: a message box and WM_CLOSE to the window (0x40B520). */
    if (world::MapGrids::Allocate(mapValue) == 0) {
        LoadTextBuffers(7, 2, 0); /* 0x40B4FD */
        MessageBoxA(window, MessageTextBuffer(), MessageCaptionBuffer(), kErrorMessageFlags);
        SendMessageA(window, static_cast<UINT>(WindowMessage::Close), 0, 0);
        SetCursor(previousCursor); /* 0x40B935 */
        return;
    }

    /* 0x40B532 to 0x40B5FD: the title; 0x40B606 to 0x40B635: the status bar (0x410560) and the flag of the file name */
    SetTitleOfParent(window);
    MapHasFileName() = 0; /* 0x46CDD0 */
    dialogs::UpdateStatusBarParts(StatusBarWindow(), mapValue, kStatusBarLimit, kStatusBarLimit, nullptr);

    /* 0x40B635 to 0x40B65A: the random map setup is reset, and its first slot takes half of the value (0x424C20 and
     * 0x424C40). The half is also the centre of the view (0x40B922). */
    const int32_t halfValue = mapValue / 2; /* 0x40B63F: (value - sign) >> 1, which is value / 2 */
    mapsupport::RandomMapSetup::Instance().Reset();
    mapsupport::RandomMapSetup::Instance().SetSlotSecondValue(1, static_cast<uint32_t>(halfValue));
    mapsupport::RandomMapSetup::Instance().SetSlotThirdValue(1, static_cast<uint32_t>(halfValue));

    /* 0x40B666 to 0x40B677: no question about a lost change, the undo log is reset, the cursor picture is recreated */
    dialogs::ConfirmationEnabled() = 0;
    world::UndoLog()->Reset();                             /* 0x4170F0 */
    objects::CursorCheck::RecreatePicture(window);         /* 0x4106A0 */

    /* 0x40B680 to 0x40B7EC: a valid random map key adds the other players (0x424970 with the empty name) and generates
     * the map (0x424490) from the record. The record has nine player entries of 0x10 bytes (0x40B799). */
    if (keyAccepted) {
        for (int32_t slot = 1; slot < keyParameters.slotCount; ++slot)
            mapsupport::RandomMapSetup::Instance().AddSlot(0, 0x80, 0x80, ""); /* 0x424970, the name 0x463788 is empty */

        views::RandomMapParameters parameters{};
        static_assert(sizeof(parameters) == sizeof(keyParameters), "the random map record is passed by value");
        memcpy(&parameters, &keyParameters, sizeof(keyParameters));
        for (auto &player : parameters.players)
            player.size = 0x10;
        views::S4R_GenerateRandomMap(parameters); /* 0x424490; its result is not read */
    }

    /* 0x40B7F3 to 0x40B8FB: the tool settings window; the victory conditions item is enabled unless the settings have
     * both mode flags (0x457188, low two bits) clear (0x40B8FB) */
    UpdateToolSettingsWindow();
    const bool victoryConditionsGrayed = (ConfirmedMapSettings().modeFlags &
                                          (MapSettings::ModeMapTypeB | MapSettings::ModeCooperation)) == 0;
    EnableMenuItem(GetMenu(GetParent(window)), static_cast<UINT>(ViewAndFileCommand::VictoryConditions),
                   victoryConditionsGrayed ? MF_GRAYED : MF_ENABLED);

    /* 0x40B922 to 0x40B930: the view is centred on the half value (0x405870), the minimap is stamped (0x4245B0) */
    application::CenterViewOnMapIndices(halfValue, halfValue);
    mapsupport::RandomMapSetup::StampSlotsIntoMinimap();
    SetCursor(previousCursor); /* 0x40B935 */
}

} // namespace

bool HandleRandomMapCommand(HWND window, uint32_t command, LPARAM lParam)
{
    (void)lParam; /* none of these cases reads it */
    if (command != kCommandNewMapAfterLoadError && command != kCommandListChoice && command != kCommandRandomMapKey)
        return false;

    /* 0x40B175 to 0x40B18C: the flag of a running command (0x46CDE8); 0x6A asks no question (0x46CE4C); then the question
     * of a lost change (0x410640) */
    CommandDialogOpen() = 1;
    if (command == kCommandNewMapAfterLoadError)
        dialogs::ConfirmationEnabled() = 0;
    if (dialogs::ConfirmWithYesNoCancel(window) != 0)
        RunRandomMapCommand(window, command);

    /* 0x40B942 to 0x40B958: the minimap of the engine is refreshed when there is an engine, the flag is cleared */
    void *engine = GfxEngineObject();
    if (engine != nullptr)
        ForceMiniMapRefresh(engine); /* 0x4450C8 */
    CommandDialogOpen() = 0;
    return true;
}

} // namespace editor::mainwindow

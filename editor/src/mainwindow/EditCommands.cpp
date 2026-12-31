/* EditCommands.cpp - the WM_COMMAND cases of 0x4086C0 at 0x40B0C0 to 0x40BBA4 (see EditCommands.hpp). Addresses in the
 * comments are the original's. */
#include <stdlib.h>
#include "mainwindow/EditCommands.hpp"

#include <commctrl.h>

#include "ControlMessage.hpp"
#include "Original.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "dialogs/LargeDialogProcs.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/ViewAndFileCommandGlobals.hpp"
#include "msvc6.h"
#include "objects/ObjectEntryLog.hpp"
#include "settings/EditorSettings.hpp"
#include "tools/MapViewRedraw.hpp"
#include "views/CursorPreview.hpp"
#include "world/MapSaveFlow.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor::mainwindow {

namespace {

/* 0x46C8F4: the flag of the tool bar button 0x11 and the menu item 0x9C77 (guess: an object layer is shown) */
int32_t &ObjectLayerFlag() { return OriginalGlobal<int32_t>(0x46C8F4); }
/* 0x46C8D8: the flag of the menu item 0x9C70 (the marks, see views\MapViewGlobals.hpp) */
int32_t &MarksShownFlag() { return OriginalGlobal<int32_t>(0x46C8D8); }
/* 0x46C8B0: 1 while the minimap window is open */
int32_t &MiniMapShownFlag() { return OriginalGlobal<int32_t>(0x46C8B0); }
/* 0x46C8D0: 1 while the tool settings window is open */
int32_t &ToolSettingsShownFlag() { return OriginalGlobal<int32_t>(0x46C8D0); }
/* 0x46C8A8, 0x46C8AC: where the minimap window is placed when it opens (x and y) */
int32_t &MiniMapLeft() { return OriginalGlobal<int32_t>(0x46C8A8); }
int32_t &MiniMapTop() { return OriginalGlobal<int32_t>(0x46C8AC); }
/* 0x46C8C8, 0x46C8CC: where the tool settings window is placed when it opens (x and y) */
int32_t &ToolSettingsLeft() { return OriginalGlobal<int32_t>(0x46C8C8); }
int32_t &ToolSettingsTop() { return OriginalGlobal<int32_t>(0x46C8CC); }
/* 0x46CE5E: a byte; while it is set, a save command is posted to SaveCommandWindow() (guess: the same byte as the
 * graphics inhibit of GfxRenderGlobals.hpp, which the original also tests) */
uint8_t &SaveCommandByte() { return OriginalGlobal<uint8_t>(0x46CE5E); }

/* 0x46B014 and 0x46B840: the message text and caption that LoadTextBuffers fills */
const char *MessageText() { return reinterpret_cast<const char *>(OriginalAddress(0x46B014)); }
const char *CaptionText() { return reinterpret_cast<const char *>(OriginalAddress(0x46B840)); }
/* 0x46CB35: the path of the map that the save command writes */
const char *MapPathText() { return reinterpret_cast<const char *>(OriginalAddress(0x46CB35)); }

/* 0x40B0A6, the tail of the menu commands: CheckMenuItem(GetMenu(GetParent(window)), id, flags) */
void CheckMenuItemOfParent(HWND window, uint32_t id, UINT flags)
{
    CheckMenuItem(GetMenu(GetParent(window)), id, flags);
}

/* 0x40A5EF, the end that several cases share */
void RedrawAndInvalidate(HWND window)
{
    tools::MapViewRedraw::Redraw(CursorColumn(), CursorRow());
    application::InvalidateClientArea(window);
}

/* 0x40B0C0, command 0x11 and the menu item 0x9C77 (which jumps here): switches the flag 0x46C8F4, sends the tool bar
 * button 0x11 its state and checks the menu item. Ends without a redraw. */
void ToggleObjectLayer(HWND window)
{
    const int32_t shown = ObjectLayerFlag() == 0;
    ObjectLayerFlag() = shown;
    SendMessageA(ToolBarWindow(), ControlMessage::ToolBarCheckButton, 0x11, shown);
    CheckMenuItemOfParent(window, 0x9C77, shown != 0 ? MF_CHECKED : MF_UNCHECKED);
}

/* 0x40B130 to 0x40B170: drops the picture under the cursor, if there is one (the original jumps to the redraw when it
 * is null, which this function leaves to its caller). */
void ReleaseCursorPicture(HWND window)
{
    views::CursorPreview *picture = CursorPicture();
    if (picture == nullptr)
        return;
    settings::S4R_EditorSettings_HideGuiSurface(reinterpret_cast<settings::EditorSettings *>(picture));
    application::InvalidateClientArea(window); /* 0x406950 */
    picture = CursorPicture();
    if (picture != nullptr) {
        settings::S4R_EditorSettings_ReleaseOwnedObject(reinterpret_cast<settings::EditorSettings *>(picture));
        free(picture);
    }
    OriginalGlobal<views::CursorPreview *>(0x46CE54) = nullptr;
}

/* 0x40B0FC, command 0x9C70: toggles the marks (flag 0x46C8D8), checks the menu item, drops the picture under the cursor
 * and redraws. */
void ToggleMarks(HWND window)
{
    const int32_t shown = MarksShownFlag() == 0;
    MarksShownFlag() = shown;
    CheckMenuItemOfParent(window, 0x9C70, shown != 0 ? MF_CHECKED : MF_UNCHECKED);
    ReleaseCursorPicture(window);
    RedrawAndInvalidate(window);
}

/* 0x40BA4C, command 0x9CA1: opens the minimap window (dialog 271) or closes it. */
void ToggleMiniMap(HWND window)
{
    if (MiniMapWindow() == nullptr) {
        CheckMenuItemOfParent(window, 0x9CA1, MF_CHECKED);
        const HWND miniMap = CreateDialogParamA(LanguageModule(), MAKEINTRESOURCEA(0x10F), window,
                                                dialogs::MiniMapDialogProc, 0);
        SetWindowPos(miniMap, nullptr, MiniMapLeft(), MiniMapTop(), 0, 0, 0x41);
        MiniMapWindow() = miniMap;
        MiniMapShownFlag() = 1;
    } else {
        CheckMenuItemOfParent(window, 0x9CA1, MF_UNCHECKED);
        DestroyWindow(MiniMapWindow());
        MiniMapWindow() = nullptr;
        MiniMapShownFlag() = 0;
    }
}

/* 0x40BAF6, command 0x9C6A: opens the tool settings window (dialog 128) or closes it. */
void ToggleToolSettings(HWND window)
{
    if (ToolSettingsWindow() == nullptr) {
        CheckMenuItemOfParent(window, 0x9C6A, MF_CHECKED);
        const HWND settings = CreateDialogParamA(LanguageModule(), MAKEINTRESOURCEA(0x80), window,
                                                 dialogs::ToolSettingsDialogProc, 0);
        SetWindowPos(settings, nullptr, ToolSettingsLeft(), ToolSettingsTop(), 0, 0, 0x41);
        ToolSettingsWindow() = settings;
        ToolSettingsShownFlag() = 1;
    } else {
        CheckMenuItemOfParent(window, 0x9C6A, MF_UNCHECKED);
        DestroyWindow(ToolSettingsWindow());
        ToolSettingsWindow() = nullptr;
        ToolSettingsShownFlag() = 0;
    }
}

/* 0x40B95F, commands 0x9C56 (saveOption false) and 0x9C84 (saveOption true): saves the map under its file name when it
 * has one (0x4107E0 with saveOption as its third argument), else sends the Save As command (0x9C58) or shows the message
 * 0x194 when saveOption is set. A save that succeeds clears ConfirmationEnabled(), resets the undo log at 0x48DB0C and
 * posts Exit (0x9C57) when SaveCommandByte() is set. The wait cursor is shown meanwhile. */
void SaveMapCommand(HWND window, bool saveOption)
{
    CommandDialogOpen() = 1;
    const HCURSOR previousCursor = SetCursor(LoadCursorA(nullptr, MAKEINTRESOURCEA(0x7F02)));
    if (MapHasFileName() != 0) {
        const int32_t saved = world::MapSaveFlow::Save(const_cast<char *>(MapPathText()), window, saveOption ? 1 : 0, 0);
        if (saved == 0) {
            LoadTextBuffers(9, 2, 0);
            MessageBoxA(window, MessageText(), CaptionText(), 0x10);
        } else {
            dialogs::ConfirmationEnabled() = 0;
            objects::S4R_ObjectEntryLog_Reset(world::UndoLog());
            if (SaveCommandByte() != 0)
                PostMessageA(SaveCommandWindow(), 0x111, 0x9C57, 0);
        }
    } else if (!saveOption) {
        SendMessageA(window, 0x111, 0x9C58, 0);
    } else {
        LoadTextBuffers(0x194, 0x189, 0);
        CommandDialogOpen() = 1;
        MessageBoxA(window, MessageText(), CaptionText(), 0x30);
    }
    SetCursor(previousCursor);
    CommandDialogOpen() = 0;
}

} // namespace

bool HandleEditCommand(HWND window, uint32_t command, LPARAM lParam)
{
    (void)lParam;
    switch (command) {
    case 0x11:   /* 0x40B0C0: the tool bar button of the layer */
    case 0x9C77: /* the menu item of the layer, its code is the same block */
        ToggleObjectLayer(window);
        return true;
    case 0x9C70: /* 0x40B0FC: the marks */
        ToggleMarks(window);
        return true;
    case 0x9C6A: /* 0x40BAF6: the tool settings window */
        ToggleToolSettings(window);
        return true;
    case 0x9C84: /* 0x40B95F: save with the option of the second menu item */
        SaveMapCommand(window, true);
        return true;
    case 0x9C56: /* 0x40B95F: save */
        SaveMapCommand(window, false);
        return true;
    case 0x9C92: /* reached from the table of 0x40A2EE; 0x40C765 ends it with 0 and nothing else */
        return true;
    case 0x9CA1: /* 0x40BA4C: the minimap window */
        ToggleMiniMap(window);
        return true;
    default:
        /* 0x40BBA1: DefWindowProc; 0x6A, 0x9C54 and 0x9C9F are HandleRandomMapCommand's */
        return false;
    }
}

} // namespace editor::mainwindow

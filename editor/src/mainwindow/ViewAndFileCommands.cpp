/* ViewAndFileCommands.cpp - the dispatch, zoom and view cases of ViewAndFileCommands.hpp. */
#include "mainwindow/ViewAndFileCommands.hpp"

#include <commctrl.h>

#include "ControlMessage.hpp"
#include "WindowMessage.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "dialogs/EditorTextDialogProcs.hpp"
#include "dialogs/LargeDialogProcs.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/ViewAndFileCommandGlobals.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "tools/MapViewRedraw.hpp"
#include "views/CursorPreview.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor::mainwindow {

namespace {

constexpr int32_t kZoomLevelCount = 8;

/* 0x4455A8: the triangle size of each zoom level */
constexpr int32_t kZoomTriangleSizes[kZoomLevelCount] = {6, 10, 14, 18, 24, 30, 38, 48};

int32_t CurrentTriangleSize() { return kZoomTriangleSizes[UserSettings().toolSizeIndex]; }

void RedrawMap() { tools::MapViewRedraw::Redraw(CursorColumn(), CursorRow()); }

/* 0x40A5EF, the end that several cases share */
void RedrawAndInvalidate(HWND window)
{
    RedrawMap();
    application::InvalidateClientArea(window);
}

void CheckMenuCommand(HWND window, ViewAndFileCommand command, bool checked)
{
    CheckMenuItem(GetMenu(GetParent(window)), static_cast<UINT>(command), checked ? MF_CHECKED : MF_UNCHECKED);
}

void RefreshMiniMap()
{
    if (GfxEngineObject() != nullptr)
        ForceMiniMapRefresh(GfxEngineObject());
}

/* 0x40998F, command 0x9C41: dialog 119 */
void ShowAboutDialog(HWND window)
{
    CommandDialogOpen() = 1;
    DialogBoxParamA(LanguageModule(), MAKEINTRESOURCEA(0x77), window, dialogs::CloseOnButtonDialogProc, 0);
    CommandDialogOpen() = 0;
}

/* 0x4098DB */
void ToggleToolSelectionWindow(HWND window)
{
    /* value0x024 is 1 while the tool selection window is open */
    if (ToolSelectionWindow() == nullptr) {
        CheckMenuCommand(window, ViewAndFileCommand::ShowToolSelection, true);
        const HWND toolSelection = CreateDialogParamA(LanguageModule(), MAKEINTRESOURCEA(0x75), window,
                                                      dialogs::ToolSelectionDialogProc, 0);
        ToolSelectionWindow() = toolSelection;
        UserSettings().value0x024 = 1;
        SetWindowPos(toolSelection, nullptr, UserSettings().toolWindowLeft, UserSettings().toolWindowTop,
                     UserSettings().toolWindowWidth, UserSettings().toolWindowHeight, SWP_SHOWWINDOW);
    } else {
        CheckMenuCommand(window, ViewAndFileCommand::ShowToolSelection, false);
        DestroyWindow(ToolSelectionWindow());
        ToolSelectionWindow() = nullptr;
        UserSettings().value0x024 = 0;
    }
}

/* 0x4099AD; value0x040 is 1 while animations are shown */
void ToggleShowAnimations(HWND window)
{
    const int32_t shown = UserSettings().value0x040 == 0;
    UserSettings().value0x040 = shown;
    CheckMenuCommand(window, ViewAndFileCommand::ShowAnimations, shown != 0);
    RedrawMap(); /* without the InvalidateClientArea of the other cases */
}

/* 0x409A80; value0x03C is 1 while objects are shown */
void ToggleShowObjects(HWND window)
{
    const int32_t shown = UserSettings().value0x03C == 0;
    UserSettings().value0x03C = shown;
    SendMessageA(ToolBarWindow(), ControlMessage::ToolBarCheckButton,
                 static_cast<WPARAM>(ViewAndFileCommand::ToolBarShowObjects), shown);
    CheckMenuCommand(window, ViewAndFileCommand::ShowObjects, shown != 0);
    RedrawAndInvalidate(window);
}

/* 0x409A0E */
void UndoCommand(HWND window)
{
    world::UndoLog()->Undo(0);
    RefreshMiniMap();
    RedrawAndInvalidate(window);
}

/* 0x409A5C */
void RedoCommand(HWND window)
{
    world::UndoLog()->Redo();
    RefreshMiniMap();
    RedrawAndInvalidate(window);
}

} // namespace

void SelectZoomLevel(HWND window, int32_t level)
{
    for (int32_t button = 0; button < kZoomLevelCount; ++button)
        SendMessageA(ToolBarWindow(), ControlMessage::ToolBarCheckButton,
                     static_cast<WPARAM>(ViewAndFileCommand::ToolBarZoomLevel0) + button, button == level);

    /* toolSizeIndex is the zoom level */
    const int32_t previousLevel = UserSettings().toolSizeIndex;
    if (previousLevel == level)
        return;
    /* without an engine nothing is written; the original then stores uninitialised stack values, here the old ones stay */
    int32_t column = CursorColumn();
    int32_t row = CursorRow();
    CenteredScreenOffsets(CursorColumn(), CursorRow(), kZoomTriangleSizes[previousLevel], kZoomTriangleSizes[level],
                          &column, &row);
    CursorColumn() = column;
    CursorRow() = row;
    UserSettings().toolSizeIndex = level;
    if (CursorPicture() != nullptr)
        CursorPicture()->Draw(window, 0, 0, 0, 0, 0, kZoomTriangleSizes[level], 1);

    DeleteObject(ZoomPen());
    ZoomPen() = CreatePen(PS_SOLID, CurrentTriangleSize(), 0xFFFFFF);
    SetTriangleSize(GfxEngineObject(), CurrentTriangleSize() << 16);
    RedrawAndInvalidate(window);
}

void ZoomByWheel(HWND window, int32_t wheelDelta)
{
    /* fine wheels and touch pads send parts of a notch: they add up, and a change of direction starts again */
    static int32_t pending = 0;
    if ((wheelDelta < 0) != (pending < 0))
        pending = 0;
    pending += wheelDelta;
    const int32_t notches = pending / WHEEL_DELTA;
    if (notches == 0)
        return;
    pending -= notches * WHEEL_DELTA;

    int32_t level = UserSettings().toolSizeIndex + notches;
    if (level < 0)
        level = 0;
    if (level >= kZoomLevelCount)
        level = kZoomLevelCount - 1;
    SelectZoomLevel(window, level);
}

bool HandleViewAndFileCommand(HWND window, uint32_t command, LPARAM lParam)
{
    switch (static_cast<ViewAndFileCommand>(command)) {
    case ViewAndFileCommand::ToolBarZoomLevel0:
    case ViewAndFileCommand::ZoomLevel0:
        SelectZoomLevel(window, 0);
        return true;
    case ViewAndFileCommand::ToolBarZoomLevel1:
    case ViewAndFileCommand::ZoomLevel1:
        SelectZoomLevel(window, 1);
        return true;
    case ViewAndFileCommand::ToolBarZoomLevel2:
    case ViewAndFileCommand::ZoomLevel2:
        SelectZoomLevel(window, 2);
        return true;
    case ViewAndFileCommand::ToolBarZoomLevel3:
    case ViewAndFileCommand::ZoomLevel3:
        SelectZoomLevel(window, 3);
        return true;
    case ViewAndFileCommand::ToolBarZoomLevel4:
    case ViewAndFileCommand::ZoomLevel4:
        SelectZoomLevel(window, 4);
        return true;
    case ViewAndFileCommand::ToolBarZoomLevel5:
    case ViewAndFileCommand::ZoomLevel5:
        SelectZoomLevel(window, 5);
        return true;
    case ViewAndFileCommand::ToolBarZoomLevel6:
    case ViewAndFileCommand::ZoomLevel6:
        SelectZoomLevel(window, 6);
        return true;
    case ViewAndFileCommand::ToolBarZoomLevel7:
    case ViewAndFileCommand::ZoomLevel7:
        SelectZoomLevel(window, 7);
        return true;
    case ViewAndFileCommand::About:
        ShowAboutDialog(window);
        return true;
    case ViewAndFileCommand::ShowToolSelection:
        ToggleToolSelectionWindow(window);
        return true;
    case ViewAndFileCommand::ShowAnimations:
        ToggleShowAnimations(window);
        return true;
    case ViewAndFileCommand::ToolBarShowObjects:
    case ViewAndFileCommand::ShowObjects:
        ToggleShowObjects(window);
        return true;
    case ViewAndFileCommand::ToolBarUndo:
    case ViewAndFileCommand::Undo:
        UndoCommand(window);
        return true;
    case ViewAndFileCommand::ToolBarRedo:
    case ViewAndFileCommand::Redo:
        RedoCommand(window);
        return true;
    case ViewAndFileCommand::CheckMap:
        CheckMapCommand(window);
        return true;
    case ViewAndFileCommand::OpenPendingMap:
        OpenMapCommand(window, false, lParam);
        return true;
    case ViewAndFileCommand::OpenMap:
        OpenMapCommand(window, true, lParam);
        return true;
    case ViewAndFileCommand::SaveMapAs:
        SaveMapAsCommand(window);
        return true;
    case ViewAndFileCommand::Exit: /* 0x40A29C */
        SendMessageA(window, WindowMessage::Close, 0, 0);
        return true;
    default:
        return false;
    }
}

} // namespace editor::mainwindow

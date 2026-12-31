/* ToolSelectionDialog.cpp - 0x40C9A0, see LargeDialogProcs.hpp. */
#include "dialogs/LargeDialogProcs.hpp"

#include <commctrl.h>

#include "Original.hpp"
#include "WindowMessage.hpp"
#include "controls/ToolSettingsControl.hpp"
#include "dialogs/EditorDialogMessages.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "mainwindow/ObjectRecordTable.hpp"

namespace editor::dialogs {

namespace {

constexpr int kToolCount = mainwindow::ObjectRecordTable::kEntryCount;
/* the added storage area record is shown after the marketplace, not at the end of the table */
constexpr int kMarketplaceTool = 100;
/* the added cart folder and its tool are shown after the war machines, the last tool of "Place Ships,Carts,Catapults" */
constexpr int kWarMachinesTool = 539;

/* menu commands sent to the parent window */
constexpr WPARAM kCloseToolWindowCommand = 0x9C53;
constexpr WPARAM kSwitchLayerCommand = 0x9C70;

const mainwindow::ObjectRecordTableEntry *ToolRecords()
{
    return mainwindow::ObjectRecordTable::Entries();
}

void SetItem(mainwindow::ToolTreeItem &entry)
{
    SendMessageA(mainwindow::ToolTree(), TVM_SETITEMA, 0, reinterpret_cast<LPARAM>(&entry.item));
}

/* shows the selected tool in bold */
void MarkSelectedTool()
{
    mainwindow::ToolTreeItem &entry =
        mainwindow::ToolTreeItems()[static_cast<int16_t>(mainwindow::UserSettings().selectedTool)];
    entry.item.mask = TVIF_STATE;
    entry.item.state = TVIS_BOLD;
    entry.item.stateMask = TVIS_BOLD;
    SetItem(entry);
}

HTREEITEM InsertTool(int index)
{
    const mainwindow::ObjectRecordTableEntry &record = ToolRecords()[index];
    const HTREEITEM *groups = mainwindow::ToolTreeGroups();
    mainwindow::ToolTreeItem &entry = mainwindow::ToolTreeItems()[index];
    if (record.group != 0 && groups[record.group] != nullptr)
        entry.hParent = groups[record.group];
    else
        entry.hParent = TVI_ROOT;
    entry.hInsertAfter = TVI_LAST;
    entry.item.mask = TVIF_TEXT;
    entry.item.pszText = const_cast<char *>(record.name);
    entry.item.cchTextMax = 30;
    const HTREEITEM item = reinterpret_cast<HTREEITEM>(
        SendMessageA(mainwindow::ToolTree(), TVM_INSERTITEMA, 0, reinterpret_cast<LPARAM>(&entry)));
    entry.item.hItem = item;
    entry.item.mask |= TVIF_HANDLE;
    return item;
}

void InsertCartTool()
{
    using mainwindow::ObjectRecordTable;
    HTREEITEM *groups = mainwindow::ToolTreeGroups();
    groups[ToolRecords()[ObjectRecordTable::kCartIndex].group] = InsertTool(ObjectRecordTable::kCartFolderIndex);
    InsertTool(ObjectRecordTable::kCartIndex);
}

void FillTree()
{
    const mainwindow::ObjectRecordTableEntry *records = ToolRecords();
    HTREEITEM *groups = mainwindow::ToolTreeGroups();
    constexpr int originalCount = mainwindow::ObjectRecordTable::kOriginalEntryCount;
    for (int index = 0; index < originalCount; ++index) {
        const HTREEITEM item = InsertTool(index);
        if (index < originalCount - 1 && records[index + 1].group > records[index].group)
            groups[records[index + 1].group] = item;
        if (index == kMarketplaceTool)
            InsertTool(mainwindow::ObjectRecordTable::kStorageAreaIndex);
        if (index == kWarMachinesTool)
            InsertCartTool();
    }
}

void Initialize(HWND dialog)
{
    RECT client;
    GetClientRect(dialog, &client);
    mainwindow::LoadTextBuffers(0xA, 0, 0);
    /* the instance is the global of the language module (0x46CE6C) */
    mainwindow::ToolTree() = CreateWindowExA(
        WS_EX_CLIENTEDGE, "SysTreeView32", mainwindow::MessageTextBuffer(), 0x50800007, client.left + 8, 28,
        client.right - client.left - 16, client.bottom - client.top - 36, dialog, nullptr, mainwindow::LanguageModule(), nullptr);
    FillTree();

    /* bold is added to the flags of the selected entry, which is then shown */
    mainwindow::ToolTreeItem &entry =
        mainwindow::ToolTreeItems()[static_cast<int16_t>(mainwindow::UserSettings().selectedTool)];
    entry.item.mask |= TVIF_STATE;
    entry.item.state |= TVIS_BOLD;
    entry.item.stateMask = TVIS_BOLD;
    SetItem(entry);
    const mainwindow::ToolTreeItem &selected =
        mainwindow::ToolTreeItems()[static_cast<int16_t>(mainwindow::UserSettings().selectedTool)];
    SendMessageA(mainwindow::ToolTree(), TVM_ENSUREVISIBLE, 0, reinterpret_cast<LPARAM>(selected.item.hItem));
}

void SelectionChanged(HWND dialog, const NMTREEVIEWA &notification)
{
    /* the old selection loses its bold text */
    mainwindow::ToolTreeItem &previous =
        mainwindow::ToolTreeItems()[static_cast<int16_t>(mainwindow::UserSettings().selectedTool)];
    previous.item.mask = TVIF_STATE;
    previous.item.state = 0;
    previous.item.stateMask = TVIS_BOLD;
    SetItem(previous);

    int selected = 0;
    for (int index = 0; index < kToolCount; ++index) {
        if (mainwindow::ToolTreeItems()[index].item.hItem == notification.itemNew.hItem) {
            selected = index;
            break;
        }
    }

    if (ToolRecords()[selected].isFolder == 0) {
        mainwindow::UserSettings().selectedTool = static_cast<uint16_t>(selected);
        mainwindow::RedrawRequested() = 1;

        if (ToolRecords()[static_cast<int16_t>(selected)].resetsToolWidth != 0 && mainwindow::ToolSettingsWindow() != nullptr) {
            CheckRadioButton(mainwindow::ToolSettingsWindow(), ToolSettingsControl::WidthPoint,
                             ToolSettingsControl::WidthBroad, ToolSettingsControl::WidthPoint);
            SendMessageA(mainwindow::ToolSettingsWindow(), WindowMessage::Command, ToolSettingsControl::WidthPoint, 0);
        }

        const int16_t tool = static_cast<int16_t>(mainwindow::UserSettings().selectedTool);
        ShowMessageForCode(ToolRecords()[tool].category);

        /* the codes 300 to 309 need the other layer, all others the first one */
        const int32_t code = ToolRecords()[static_cast<int16_t>(mainwindow::UserSettings().selectedTool)].category;
        const bool otherLayerCode = code >= 300 && code <= 309;
        if (otherLayerCode != (mainwindow::UserSettings().value0x058 != 0))
            SendMessageA(GetParent(dialog), WindowMessage::Command, kSwitchLayerCommand, 0);
    }
    MarkSelectedTool();
}

} // namespace

INT_PTR WINAPI ToolSelectionDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_MOVE: {
        RECT rectangle;
        GetWindowRect(dialog, &rectangle);
        mainwindow::UserSettings().toolWindowTop = rectangle.top;
        mainwindow::UserSettings().toolWindowLeft = rectangle.left;
        return 1;
    }
    case WM_SIZE: {
        RECT rectangle;
        GetWindowRect(dialog, &rectangle);
        const int32_t width = rectangle.right - rectangle.left;
        const int32_t height = rectangle.bottom - rectangle.top;
        mainwindow::UserSettings().toolWindowWidth = width;
        mainwindow::UserSettings().toolWindowHeight = height;
        if (mainwindow::ToolTree() != nullptr)
            SetWindowPos(mainwindow::ToolTree(), nullptr, 0, 0, width - 24, height - 60,
                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOOWNERZORDER);
        return 1;
    }
    case WM_CLOSE:
        SendMessageA(GetParent(dialog), WindowMessage::Command, kCloseToolWindowCommand, 0);
        return 1;
    case WindowMessage::Notify: {
        const NMHDR &header = *reinterpret_cast<const NMHDR *>(lParam);
        if (header.code == static_cast<UINT>(TVN_SELCHANGEDA))
            SelectionChanged(dialog, *reinterpret_cast<const NMTREEVIEWA *>(lParam));
        return 1;
    }
    case WindowMessage::InitDialog:
        Initialize(dialog);
        return 1;
    case WindowMessage::Command:
        if (LOWORD(wParam) == 0x10) /* WM_CLOSE's number as a command id, as the original tests it */
            DestroyWindow(dialog);
        return 1;
    default:
        return 0;
    }
}

} // namespace editor::dialogs

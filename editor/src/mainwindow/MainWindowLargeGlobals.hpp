/* MainWindowLargeGlobals.hpp - globals of S4Editor.exe used by the functions of mainwindow_large.txt. Names come from
 * their use; a guess is marked. */
#pragma once

#include "mainwindow/ObjectRecordTable.hpp"
#include "mainwindow/ToolTreeItem.hpp"
#include <stdint.h>
#include <windows.h>

#include <commctrl.h>

#include "Original.hpp"
#include "world/ConfirmedMapStorage.hpp"
#include "mainwindow/MapSettings.hpp"
#include "objects/ObjectFootprint.hpp"
#include "mainwindow/RandomMapKeyParameters.hpp"
#include "mainwindow/UserSettingsBlock.hpp"

namespace editor::mainwindow {

/* 0x463B48: the random map settings being edited. */
inline RandomMapKeyParameters &RandomMapParameters() {
    static RandomMapKeyParameters parameters = {};
    return parameters;
}

/* 0x46CEB0: the caller's record of the random map dialog (its LPARAM). */
inline RandomMapKeyParameters *&RandomMapDialogResult() { return OriginalGlobal<RandomMapKeyParameters *>(0x46CEB0); }

/* 0x46AA80: 8 landscape object brushes of 16 dwords (8 objects, then 8 frequencies); 0x46C928: the confirmed copy. */
inline int32_t (&EditedBrushes())[8][16] { return OriginalGlobal<int32_t[8][16]>(0x46AA80); }
inline int32_t (&ConfirmedBrushes())[8][16] { return OriginalGlobal<int32_t[8][16]>(0x46C928); }

/* 0x46C878: the brush shown in the dialog; 0x46CB28: the confirmed one. */
inline int32_t &EditedBrushNumber() { return OriginalGlobal<int32_t>(0x46C878); }
inline int32_t &ConfirmedBrushNumber() { return OriginalGlobal<int32_t>(0x46CB28); }


/* 0x463B08: the map settings shown in their dialog; 0x457188: the confirmed ones. */
inline MapSettings &EditedMapSettings() {
    static MapSettings settings = {};
    return settings;
}
inline MapSettings &ConfirmedMapSettings() { return world::ConfirmedMapStorageInstance().settings; }

/* 0x485258: nonzero disables the check box "change alliances at start" (guess: an alliance setting forbids it). */
inline uint8_t &AllianceChangeBlocked() { return OriginalGlobal<uint8_t>(0x485258); }

/* 0x46CEAC: 1 while the party dialog shows a player that is not deactivated. */
inline int32_t &ShownPartyActive() { return OriginalGlobal<int32_t>(0x46CEAC); }


/* 0x46C880: the user settings block, kept in "S4Editor.uif". */
inline UserSettingsBlock &UserSettings() { return OriginalGlobal<UserSettingsBlock>(0x46C880); }

/* 0x46CDAC: the child window that shows the map. */
inline HWND &MapViewWindow() { return OriginalGlobal<HWND>(0x46CDAC); }
/* 0x46CDB0: the tool bar; 0x46CDBC: the minimap's window (guess); 0x46CDC0: the status bar. */
inline HWND &ToolBarWindow() { return OriginalGlobal<HWND>(0x46CDB0); }
inline HWND &MiniMapWindow() { return OriginalGlobal<HWND>(0x46CDBC); }
inline HWND &StatusBarWindow() { return OriginalGlobal<HWND>(0x46CDC0); }

/* 0x46CD88, 0x46CD8C: the two coordinates passed to 0x417BA0 (guess: the map position under the cursor). */
inline int32_t &CursorColumn() { return OriginalGlobal<int32_t>(0x46CD88); }
inline int32_t &CursorRow() { return OriginalGlobal<int32_t>(0x46CD8C); }

/* 0x46CE50: set to 1 when the view has to be drawn again (guess). */
inline int32_t &RedrawRequested() { return OriginalGlobal<int32_t>(0x46CE50); }
/* 0x46CDDC: set to 1 after a size change. 0x46CDE0: 1 while the window is moved or sized. 0x46CDE4: 1 while a menu is
 * open. */
inline int32_t &WindowSizeChanged() { return OriginalGlobal<int32_t>(0x46CDDC); }
inline int32_t &InSizeMove() { return OriginalGlobal<int32_t>(0x46CDE0); }
inline int32_t &InMenuLoop() { return OriginalGlobal<int32_t>(0x46CDE4); }

/* 0x46CEA4: set while the minimap is dragged. */
inline uint8_t &MiniMapDragging() { return OriginalGlobal<uint8_t>(0x46CEA4); }

/* 0x48DB14: cleared on a size change (meaning unknown). */
inline uint8_t &SizeChangeByte() { return OriginalGlobal<uint8_t>(0x48DB14); }


/* 0x46CE78: the tree view of the tool window. */
inline HWND &ToolTree() { return OriginalGlobal<HWND>(0x46CE78); }

/* 0x463C30: one tree item per record of the table at 0x44F0C0. */
inline ToolTreeItem (&ToolTreeItems())[ObjectRecordTable::kEntryCount] {
    static ToolTreeItem items[ObjectRecordTable::kEntryCount] = {};
    return items;
}

/* 0x46CE7C: the tree item of each group, set while the tree is filled; the number of groups is not known. */
inline HTREEITEM *ToolTreeGroups() { return &OriginalGlobal<HTREEITEM>(0x46CE7C); }

/* 0x46CDB8: a window with the radio buttons 0x3EC to 0x3F2 (guess: the tool settings). */
inline HWND &ToolSettingsWindow() { return OriginalGlobal<HWND>(0x46CDB8); }


/* 0x456F28: the garrison shown by the garrison dialog; 0x46AA58: its trial copy; 0x46CD80: the building's index in the
 * list of 0x48DB00. */
inline objects::ObjectFootprint &EditedGarrison() {
    static objects::ObjectFootprint garrison = {{1, 0, 0, 0, 0, 0, 0, 0, 0}};
    return garrison;
}
inline objects::ObjectFootprint &TrialGarrison() { return OriginalGlobal<objects::ObjectFootprint>(0x46AA58); }
inline int32_t &GarrisonBuildingIndex() { return OriginalGlobal<int32_t>(0x46CD80); }

} // namespace editor::mainwindow

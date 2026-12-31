/* ToolTreeItem.hpp - one record of the tool tree at 0x463C30: TVINSERTSTRUCTA as the original was compiled with it
 * (0x34 bytes: the item part has the room of the first TVITEMEXA). The current headers' structure is larger. */
#pragma once

#include <windows.h>
#include <commctrl.h>
#include <stdint.h>

namespace editor::mainwindow {

struct ToolTreeItem {
    HTREEITEM hParent;
    HTREEITEM hInsertAfter;
    TVITEMA item;
    uint8_t unusedExtension[4];
};

static_assert(sizeof(ToolTreeItem) == 0x34, "ToolTreeItem size");

} // namespace editor::mainwindow

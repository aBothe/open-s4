/* ObjectEntryLog_Replay.cpp - undo (0x4171F0 with its second half 0x417340) and redo (0x417690) of the log: each entry
 * is applied to the map and keeps what it replaced, so that the other direction can apply it again. */
#include "objects/ObjectEntryLog.hpp"

#include "Original.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "objects/ObjectGlobals.hpp"
#include "objects/ObjectRecordList.hpp"
#include "tools/ToolEntryList6.hpp"
#include "tools/ToolEntryList8.hpp"
#include "tools/ToolGlobals.hpp"
#include "views/MapMarks.hpp"
#include "world/MapGrids.hpp"

namespace editor {
namespace objects {

namespace {

/* 0x46CE60: the graphics engine; the two calls are read from the editor's import table (stdcall, the engine first) */
inline void *Engine() { return OriginalGlobal<void *>(0x46CE60); }

inline void UpdateWorldPosition(int32_t cell) {
    OriginalGlobal<void(CC_STDCALL *)(void *, int32_t)>(0x445074)(Engine(), cell);
}

inline void SetDarkLand(int32_t x, int32_t y, bool dark) {
    OriginalGlobal<void(CC_STDCALL *)(void *, int32_t, int32_t, bool)>(0x445078)(Engine(), x, y, dark);
}

/* 0x48DB00, 0x48DAF8, 0x48DAFC, 0x48DAF4 */
inline ObjectRecordList *Records() { return OriginalGlobal<ObjectRecordList *>(0x48DB00); }
inline tools::ToolEntryList6 *EntryList6() { return OriginalGlobal<tools::ToolEntryList6 *>(0x48DAF8); }
inline tools::ToolEntryList8 *EntryList8() { return OriginalGlobal<tools::ToolEntryList8 *>(0x48DAFC); }
inline tools::ToolEntryList8 *ObjectCellsList() { return OriginalGlobal<tools::ToolEntryList8 *>(0x48DAF4); }

/* exchanges a byte of the map with the low byte of the entry's secondary word */
inline void SwapByte(uint8_t &mapByte, uint16_t &secondary) {
    uint8_t previous = mapByte;
    mapByte = static_cast<uint8_t>(secondary);
    secondary = previous;
}

/* the switch over the entry kind, the same in both directions. The entry is read again after calls, as in the original,
 * through the reference to the entries pointer. */
void ApplyEntry(void *const &entries, int32_t index, bool *objectsChanged, bool *ownersChanged) {
    auto entry = [&]() -> ObjectEntryLog::Entry & { return static_cast<ObjectEntryLog::Entry *>(entries)[index]; };

    if (entry().kind <= 1 && Engine() != nullptr) {
        UpdateWorldPosition(entry().value);
    }
    uint32_t key = entry().value;
    int32_t x = key & 0xFFFF;
    int32_t y = key >> 16;

    switch (entry().kind) {
    case 0:
    case 1: {
        uint8_t &mapByte = GroundGrid()[key * 4 + entry().kind];
        uint8_t previous = mapByte;
        mapByte = static_cast<uint8_t>(entry().secondary);
        UpdateWorldPosition(entry().value);
        entry().secondary = previous;
        break;
    }
    case 2: {
        *objectsChanged = true;
        uint8_t previous = CellInfoGrid()[key * 4];
        CellInfoGrid()[key * 4] = static_cast<uint8_t>(entry().secondary);
        tools::CellWordsGlobal()[key] = entry().secondary;
        entry().secondary = previous;
        break;
    }
    case 3:
        SwapByte(CellInfoGrid()[key * 4 + 2], entry().secondary);
        break;
    case 4:
        *ownersChanged = true;
        SwapByte(CellInfoGrid()[key * 4 + 1], entry().secondary);
        break;
    case 5:
        if (Records() != nullptr) {
            Records()->CommitOrRemoveStagedRecord();
        }
        break;
    case 7:
        SwapByte(CellInfoGrid()[key * 4 + 3], entry().secondary);
        views::S4R_UpdateCellMark(entry().value);
        break;
    case 8:
        SwapByte(tools::CellFlagsGlobal()[key], entry().secondary);
        break;
    case 9:
        if ((tools::CellFlagsGlobal()[y * mapsupport::MapWidth() + x] & 4) != 0) {
            EntryList6()->RemoveEntry(x, y, 0xFF);
        } else {
            EntryList6()->Add(x, y, entry().secondary >> 8, entry().secondary & 0xFF, 0);
        }
        break;
    case 10:
        if ((tools::CellFlagsGlobal()[y * mapsupport::MapWidth() + x] & 8) != 0) {
            EntryList8()->Remove(x, y, (entry().secondary & 0x10) != 0 ? 1 : 0);
        } else {
            uint16_t secondary = entry().secondary;
            EntryList8()->Add(x, y, secondary >> 8, secondary & 0xF, (secondary & 0x10) != 0 ? 1 : 0, 0);
        }
        break;
    case 11: {
        int32_t previous = EntryList8()->ValueAt(x, y);
        EntryList8()->SetValueAt(x, y, entry().secondary);
        entry().secondary = static_cast<uint16_t>(previous);
        break;
    }
    case 12: {
        int32_t previous = EntryList8()->KindAt(x, y);
        EntryList8()->SetKindAt(x, y, entry().secondary);
        entry().secondary = static_cast<uint16_t>(previous);
        break;
    }
    case 13:
        if (Engine() != nullptr) {
            int32_t width = mapsupport::MapWidth();
            int32_t cell = static_cast<int32_t>(key);
            SetDarkLand(cell % width, cell / width, entry().secondary == 0);
        }
        entry().secondary = entry().secondary == 0 ? 1 : 0;
        break;
    case 14: {
        uint8_t &mapByte = GroundGrid()[key * 4 + 2];
        uint8_t current = mapByte;
        mapByte = static_cast<uint8_t>(((static_cast<uint8_t>(entry().secondary) ^ current) & 0x20) ^ current);
        entry().secondary = current & 0x20;
        break;
    }
    default:
        break;
    }
}

/* what follows both directions when the whole log was replayed */
void RefreshAfterReplay(bool objectsChanged, bool ownersChanged, uint32_t tag) {
    if (objectsChanged && ObjectCellsList() != nullptr) {
        ObjectCellsList()->ResetAll();
    }
    if (ownersChanged && Records() != nullptr) {
        Records()->MarkBorderCells();
    }
    world::MapGrids::Fixup(static_cast<int32_t>(tag), 1);
}

} // namespace

/* 0x4171F0 (thiscall, one argument; ret 4). With a nonzero toMark only the entries from the mark (+0x20) on are undone
 * and nothing is refreshed; otherwise all are, and the log is left ready for Redo. */
void ObjectEntryLog::Undo(uint32_t toMark) {
    unknown28 = 1;
    bool objectsChanged = false;
    bool ownersChanged = false;
    int32_t stop = toMark != 0 ? static_cast<int32_t>(unknown20) : 0;
    for (int32_t index = static_cast<int32_t>(nextIndex) - 1; index >= stop; --index) {
        ApplyEntry(entries, index, &objectsChanged, &ownersChanged);
    }
    if (toMark != 0) {
        nextIndex = unknown20;
        if (nextIndex == 0) {
            unknown04 = 0;
            active = 1;
        }
    } else {
        unknown18 = nextIndex;
        nextIndex = 0;
        unknown04 = 0;
        unknown08 = 1;
        active = 1;
        RefreshAfterReplay(objectsChanged, ownersChanged, tag);
    }
    buffer = nullptr;
    unknown28 = 0;
}

/* 0x417690 (thiscall, no arguments; ret). */
void ObjectEntryLog::Redo() {
    unknown28 = 1;
    bool objectsChanged = false;
    bool ownersChanged = false;
    for (int32_t index = 0; index < static_cast<int32_t>(unknown18); ++index) {
        ApplyEntry(entries, index, &objectsChanged, &ownersChanged);
    }
    nextIndex = unknown18;
    unknown18 = 0;
    unknown04 = 1;
    unknown08 = 0;
    active = 1;
    RefreshAfterReplay(objectsChanged, ownersChanged, tag);
    unknown28 = 0;
}

void CC_THISCALL S4R_ObjectEntryLog_Undo(ObjectEntryLog *self, uint32_t toMark) { self->Undo(toMark); }

void CC_THISCALL S4R_ObjectEntryLog_Redo(ObjectEntryLog *self) { self->Redo(); }

} // namespace objects
} // namespace editor

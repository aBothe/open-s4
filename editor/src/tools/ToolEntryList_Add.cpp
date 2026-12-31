/* ToolEntryList_Add.cpp - adding to and removing from the entry lists of the tools: ToolEntryList8 (0x411BA0, 0x411E90)
 * and ToolEntryList6 (0x412A50). Both lists are kept ordered by row. */
#include "tools/ToolEntryList6.hpp"
#include "tools/ToolEntryList8.hpp"


#include "Original.hpp"
#include "mainwindow/ObjectRecordTable.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectGlobals.hpp"
#include "tools/NeighbourCells.hpp"
#include "tools/ToolGlobals.hpp"
#include "tools/ToolKindTables.hpp"

namespace editor {
namespace tools {

namespace {

/* memmove (MSVCRT.dll, through the compiler builtin) */
inline void MoveEntries(void *destination, const void *source, uint32_t byteCount) {
    __builtin_memmove(destination, source, byteCount);
}

/* the cells that an entry of ToolEntryList8 covers: the cell and the six around it (0x448274) */
constexpr int32_t kEntrySize = 2;

/* whether an entry may stand on the cell without the keep-always argument */
inline bool IsCellFree(int32_t cell) {
    return (GroundTypeFlagByte(objects::GroundGrid()[cell * 4 + 1]) & 0x10) == 0 && CellInfoGlobal()[cell * 4 + 2] == 0 &&
           CellInfoGlobal()[cell * 4] == 0 && CellFlagsGlobal()[cell] == 0;
}

/* whether a cell of the given size around x, y has any flag */
bool HasFlaggedCell(int32_t x, int32_t y, int32_t size) {
    int32_t offsetX;
    int32_t offsetY;
    NextCellOffset(&offsetX, &offsetY, 1);
    int32_t cells = CellCountOfSize(size);
    for (int32_t step = 0; step < cells; ++step) {
        if (IsOnMap(x + offsetX, y + offsetY) &&
            CellFlagsGlobal()[(y + offsetY) * MapWidthGlobal() + x + offsetX] != 0) {
            return true;
        }
        NextCellOffset(&offsetX, &offsetY, 0);
    }
    return false;
}

inline bool IsGroundOfSpecialRefusal(uint8_t groundType) {
    return groundType == 0x15 || groundType == 0x50 || groundType == 0x51;
}

} // namespace

/* 0x411BA0 */
int32_t ToolEntryList8::Add(int32_t x, int32_t y, int32_t kind, int32_t value, int32_t keepAlways, int32_t testOnly) {
    if (!IsOnMap(x, y) || count >= capacity) {
        return 0;
    }
    int32_t cell = MapWidthGlobal() * y + x;
    int32_t index = FindIndex(x, y);
    if (testOnly != 0) {
        if (index != -1 || keepAlways != 0) {
            return 1;
        }
        return IsCellFree(cell) ? 1 : 0;
    }
    uint32_t key = (static_cast<uint32_t>(y) << 16) + x;
    if (index != -1) {
        RecordUndoChange(key, 0xC, entries[index].kind);
        entries[index].kind = static_cast<uint8_t>(kind);
        uint16_t &word = CellWordsGlobal()[MapWidthGlobal() * y + x];
        word = static_cast<uint16_t>((word & 0xF000) + (kind + (word & 0xF00)));
        return 1;
    }
    if (keepAlways == 0 && !IsCellFree(cell)) {
        return 0;
    }

    int32_t offsetX;
    int32_t offsetY;
    NextCellOffset(&offsetX, &offsetY, 1);
    int32_t cells = CellCountOfSize(kEntrySize);
    for (int32_t step = 0; step < cells; ++step) {
        if (IsOnMap(x + offsetX, y + offsetY)) {
            int32_t other = cell + MapWidthGlobal() * offsetY + offsetX;
            RecordUndoChange(other, 8, CellFlagsGlobal()[other]);
            CellFlagsGlobal()[other] |= 8;
        }
        NextCellOffset(&offsetX, &offsetY, 0);
    }

    int32_t position = 0;
    while (position < count && static_cast<int32_t>(entries[position].y) < y) {
        ++position;
    }
    if (position < count) {
        MoveEntries(&entries[position + 1], &entries[position], (count - position) * sizeof(ToolEntry8));
    }
    entries[position].x = static_cast<uint16_t>(x);
    entries[position].y = static_cast<uint16_t>(y);
    entries[position].kind = static_cast<uint8_t>(kind);
    entries[position].value = static_cast<uint8_t>(value);
    entries[position].unknown6 = 0xFE;
    int32_t stored = value;
    if (keepAlways != 0) {
        stored = value + 0xF0;
        entries[position].unknown6 = 0;
    }
    ++count;
    RecordUndoChange(key, 0xA, (static_cast<uint32_t>(kind) << 8) + stored);
    CellWordsGlobal()[MapWidthGlobal() * y + x] = static_cast<uint16_t>((((stored & 0xF) + 0xF) << 8) + kind);
    return 1;
}

/* 0x411E90 */
int32_t ToolEntryList8::Remove(int32_t x, int32_t y, int32_t force) {
    int32_t index = 0;
    for (; index < count; ++index) {
        if (static_cast<int32_t>(entries[index].x) == x && static_cast<int32_t>(entries[index].y) == y) {
            break;
        }
    }
    if (index >= count) {
        return 0;
    }
    if (force == 0 && entries[index].unknown6 == 0) {
        return 0;
    }

    int32_t cell = MapWidthGlobal() * y + x;
    int32_t offsetX;
    int32_t offsetY;
    NextCellOffset(&offsetX, &offsetY, 1);
    int32_t cells = CellCountOfSize(kEntrySize);
    for (int32_t step = 0; step < cells; ++step) {
        if (IsOnMap(x + offsetX, y + offsetY)) {
            int32_t other = cell + MapWidthGlobal() * offsetY + offsetX;
            RecordUndoChange(other, 8, CellFlagsGlobal()[other]);
            CellFlagsGlobal()[other] &= 0xF7;
        }
        NextCellOffset(&offsetX, &offsetY, 0);
    }

    uint32_t stored = entries[index].value;
    if (entries[index].unknown6 == 0) {
        stored += 0xF0;
    }
    RecordUndoChange((static_cast<uint32_t>(y) << 16) + x, 0xA,
                     (static_cast<uint32_t>(entries[index].kind) << 8) + stored);
    CellWordsGlobal()[MapWidthGlobal() * y + x] = 0;
    if (count > 1 && index < count - 1) {
        MoveEntries(&entries[index], &entries[index + 1], (count - (index + 1)) * sizeof(ToolEntry8));
    }
    --count;
    unknownC = 1;
    return 1;
}

/* 0x412A50. The kinds 0xC9 to 0xCB and 0xCC have their own cell tests (guess: special map markers). */
int32_t ToolEntryList6::Add(int32_t x, int32_t y, int32_t kind, int32_t value, int32_t testOnly) {
    if (!IsOnMap(x, y)) {
        return 0;
    }
    uint32_t slotType = mapsupport::RandomMapSetup::Instance().SlotFirstValue(value);
    int32_t selected = OriginalGlobal<int16_t>(0x46CB2C);
    uint8_t allowed = mainwindow::ObjectRecordTable::At(static_cast<uint32_t>(selected)).allowedSlotTypes & 0x1F;
    if ((allowed & static_cast<uint8_t>(1u << (slotType & 0x1F))) == 0) {
        return 0;
    }
    bool isRangeMarker = kind == 0xC9 || kind == 0xCA || kind == 0xCB;
    bool isSingleMarker = kind == 0xCC;
    if (count >= capacity) {
        return 0;
    }

    int32_t cell = MapWidthGlobal() * y + x;
    if (isRangeMarker) {
        uint8_t ground = objects::GroundGrid()[cell * 4 + 1];
        if (ground < 5 || ground > 7) {
            return 0;
        }
        /* 331 cells (0x448298) */
        if (HasFlaggedCell(x, y, 11)) {
            return 0;
        }
    } else {
        if (CellInfoGlobal()[cell * 4 + 2] != 0 || CellFlagsGlobal()[cell] != 0 ||
            IsGroundOfSpecialRefusal(objects::GroundGrid()[cell * 4 + 1])) {
            return 0;
        }
        /* 19 cells (0x448278) */
        if (isSingleMarker && HasFlaggedCell(x, y, 3)) {
            return 0;
        }
    }

    slotType = mapsupport::RandomMapSetup::Instance().SlotFirstValue(value);
    if (slotType == 0xFF || (slotType == 3 && kind >= 0x43)) {
        return 0;
    }
    /* the index is not checked below 0, as in the original */
    if (kind < 0x43 && kKindAllowed[5 * kind + static_cast<int32_t>(slotType)] == 0) {
        return 0;
    }
    if (CellInfoGlobal()[cell * 4 + 1] != value) {
        /* on another owner's ground: only the kinds 0x1D to 0x3F except 0x38 to 0x3B, and the markers */
        bool anyOwner = static_cast<uint32_t>(kind - 0x1D) <= 0x22 && !(kind >= 0x38 && kind <= 0x3B);
        if (!anyOwner && !isRangeMarker && !isSingleMarker) {
            return 0;
        }
    }
    if (testOnly != 0) {
        return 1;
    }

    RecordUndoChange(cell, 8, CellFlagsGlobal()[cell]);
    CellFlagsGlobal()[cell] |= 4;
    int32_t position = 0;
    while (position < count && static_cast<int32_t>(entries[position].y) < y) {
        ++position;
    }
    if (position < count) {
        MoveEntries(&entries[position + 1], &entries[position], (count - position) * sizeof(ToolEntry6));
    }
    entries[position].x = static_cast<uint16_t>(x);
    entries[position].y = static_cast<uint16_t>(y);
    entries[position].kind = static_cast<uint8_t>(kind);
    entries[position].value = static_cast<uint8_t>(value);
    ++count;
    RecordUndoChange((static_cast<uint32_t>(y) << 16) + x, 9, (static_cast<uint32_t>(kind) << 8) + value);
    CellWordsGlobal()[MapWidthGlobal() * y + x] = static_cast<uint16_t>(((value + 0x1F) << 8) + kind);
    return 1;
}

int32_t CC_THISCALL S4R_ToolEntryList8_Add(ToolEntryList8 *self, int32_t x, int32_t y, int32_t kind, int32_t value,
                                           int32_t keepAlways, int32_t testOnly) {
    return self->Add(x, y, kind, value, keepAlways, testOnly);
}

int32_t CC_THISCALL S4R_ToolEntryList8_Remove(ToolEntryList8 *self, int32_t x, int32_t y, int32_t force) {
    return self->Remove(x, y, force);
}

int32_t CC_THISCALL S4R_ToolEntryList6_Add(ToolEntryList6 *self, int32_t x, int32_t y, int32_t kind, int32_t value,
                                           int32_t testOnly) {
    return self->Add(x, y, kind, value, testOnly);
}

} // namespace tools
} // namespace editor

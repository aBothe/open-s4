/* ToolEntryList6_Removal.cpp - the removal members of ToolEntryList6: 0x412850 (RemoveEntriesWithValue) and 0x4128D0
 * (RemoveEntry). Both thiscall. The kind and mode names are guesses from the tests the original makes. */
#include "tools/ToolEntryList6.hpp"

#include "tools/ToolGlobals.hpp"

namespace editor {
namespace tools {

namespace {

constexpr int32_t kFlaggedKindLow = 0xC9;  /* kinds 0xC9 to 0xCB form one range in the tests */
constexpr int32_t kFlaggedKindHigh = 0xCB;
constexpr int32_t kMarkedKind = 0xCC;
constexpr int32_t kModeFlaggedKinds = 1;   /* removes only the kinds 0xC9 to 0xCB */
constexpr int32_t kModeMarkedKind = 2;     /* removes only kind 0xCC */
constexpr int32_t kModeAllKinds = 0xFF;    /* removes any kind */
constexpr uint8_t kClearedCellFlagsMask = 0xFB; /* clears the cell flag 0x04 */
constexpr int32_t kUndoTagCellFlags = 8;   /* undo tag of the cell flags of the removed cell */
constexpr int32_t kUndoTagEntryKindValue = 9; /* undo tag of the kind and value of the removed record */

/* the removal decision of RemoveEntry for the record's kind; mode 0 is the default branch */
bool ShouldRemoveForMode(uint8_t kind, int32_t mode) {
    bool isFlaggedKind = kind >= kFlaggedKindLow && kind <= kFlaggedKindHigh;
    bool isMarkedKind = kind == kMarkedKind;
    switch (mode) {
    case kModeFlaggedKinds:
        return isFlaggedKind;
    case kModeMarkedKind:
        return isMarkedKind;
    case kModeAllKinds:
        return true;
    default:
        return !isMarkedKind && !isFlaggedKind;
    }
}

/* removes the record at index (it has the x and y of the call): two undo steps, the cell's flag 0x04 is cleared, the records
 * after it move down one slot, the cell word is cleared and the count drops by one */
bool RemoveFoundEntry(ToolEntryList6 &list, int32_t index, int32_t x, int32_t y, int32_t mode) {
    const ToolEntry6 entry = list.entries[index];
    if (!ShouldRemoveForMode(entry.kind, mode)) {
        return false;
    }
    uint32_t cellIndex = uint32_t(MapWidthGlobal()) * uint32_t(y) + uint32_t(x);

    uint8_t cellFlags = CellFlagsGlobal()[cellIndex];
    RecordUndoChange(cellIndex, kUndoTagCellFlags, cellFlags);
    RecordUndoChange((uint32_t(y) << 16) + uint32_t(x), kUndoTagEntryKindValue,
                     (uint32_t(entry.kind) << 8) + uint32_t(entry.value));
    CellFlagsGlobal()[cellIndex] = CellFlagsGlobal()[cellIndex] & kClearedCellFlagsMask;

    if (list.count > 1 && index < list.count - 1) {
        uint32_t bytesAfterRemoved = uint32_t(list.count) * 6u - uint32_t(index + 1) * 6u;
        __builtin_memmove(&list.entries[index], &list.entries[index + 1], bytesAfterRemoved);
    }

    CellWordsGlobal()[cellIndex] = 0;
    list.count = list.count - 1;
    return true;
}

} // namespace

/* 0x412850: the scan restarts from the first record after each removal, so a removal never skips a record. */
int32_t ToolEntryList6::RemoveEntriesWithValue(int32_t value) {
    bool removedOne = true;
    while (removedOne) {
        removedOne = false;
        for (int32_t index = 0; count > 0 && index < count; ++index) {
            const ToolEntry6 entry = entries[index];
            if (static_cast<int32_t>(entry.value) == value && RemoveEntry(entry.x, entry.y, 0) != 0) {
                removedOne = true;
                break;
            }
        }
    }
    return count;
}

/* 0x4128D0: the first record with x and y decides; when it is not removed, the scan stops with 0. */
int32_t ToolEntryList6::RemoveEntry(int32_t x, int32_t y, int32_t mode) {
    int32_t recordCount = count;
    for (int32_t index = 0; index < recordCount; ++index) {
        const ToolEntry6 &entry = entries[index];
        if (static_cast<int32_t>(entry.x) == x && static_cast<int32_t>(entry.y) == y) {
            return RemoveFoundEntry(*this, index, x, y, mode) ? 1 : 0;
        }
    }
    return 0;
}

int32_t CC_THISCALL S4R_ToolEntryList6_RemoveEntriesWithValue(ToolEntryList6 *self, int32_t value) {
    return self->RemoveEntriesWithValue(value);
}

int32_t CC_THISCALL S4R_ToolEntryList6_RemoveEntry(ToolEntryList6 *self, int32_t x, int32_t y, int32_t mode) {
    return self->RemoveEntry(x, y, mode);
}

/* 0x412F80: the skipped kinds are those the original's jump table sends to its continue step (offsets 0 to 0x22 from 0x1D,
 * except 27 to 30, which are the kinds 0x38 to 0x3B that are checked). Kinds outside the table are checked. */
namespace {
constexpr uint32_t kFirstSwitchKind = 0x1D;
constexpr uint32_t kSwitchKindOffsetLimit = 0x22;
constexpr uint32_t kCheckedOffsetFirst = 27;
constexpr uint32_t kCheckedOffsetLast = 30;

bool IsSkippedKindOfCellKindScan(uint8_t kind) {
    uint32_t offset = uint32_t(kind) - kFirstSwitchKind;
    if (offset > kSwitchKindOffsetLimit) {
        return false;
    }
    return offset < kCheckedOffsetFirst || offset > kCheckedOffsetLast;
}
} // namespace

int32_t ToolEntryList6::RemoveEntriesOtherThanCellKind() {
    bool removedOne = true;
    while (removedOne) {
        removedOne = false;
        for (int32_t index = 0; index < count; ++index) {
            const ToolEntry6 entry = entries[index];
            if (IsSkippedKindOfCellKindScan(entry.kind)) {
                continue;
            }
            uint32_t cellIndex = uint32_t(entry.y) * uint32_t(MapWidthGlobal()) + uint32_t(entry.x);
            uint8_t cellKind = CellInfoGlobal()[cellIndex * 4u + 1u];
            if (cellKind != entry.value && RemoveEntry(entry.x, entry.y, 0) != 0) {
                removedOne = true;
                break;
            }
        }
    }
    return count;
}

int32_t CC_THISCALL S4R_ToolEntryList6_RemoveEntriesOtherThanCellKind(ToolEntryList6 *self) {
    return self->RemoveEntriesOtherThanCellKind();
}

} // namespace tools
} // namespace editor

/* ToolEntryList6.hpp - a list of ToolEntry6 records (guess: the cells of a second tool layer). Layout as ToolEntryList8:
 * the vtable 0x445BF8 at +0 (set by the constructor 0x412670), the count at +4, a capacity at +8 and the entries at +0x10.
 * Nothing after +0x14 is known. */
#ifndef EDITOR_TOOLS_TOOLENTRYLIST6_HPP
#define EDITOR_TOOLS_TOOLENTRYLIST6_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"
#include "tools/ChunkHeader.hpp"
#include "tools/ToolEntry6.hpp"

namespace editor {
namespace tools {

class ToolEntryList6 {
public:
    /* 0x4128A0 (thiscall, no arguments; ret; returns al): true when a record has a kind from 0x3D to 0x41. */
    bool HasKindFrom3DTo41();

    /* 0x412EB0 (thiscall, no arguments; ret; returns the count in eax): sets bit 0x04 of the flags of each record's cell and
     * writes ((value + 0x1F) << 8) + kind into the cell word. */
    int32_t WriteEntriesToCellGrids();

    /* 0x412F30 (thiscall, one stack argument value; ret 4; returns 1 or 0). With value -1 it returns 1 when there is any
     * record, else 0; otherwise 1 when a record has that value. */
    int32_t HasValue(int32_t value);

    /* 0x412670 (thiscall, no arguments; ret; returns this in eax): the constructor of the list. The vtable 0x445BF8, count 0,
     * unknownC 0, the capacity of EntryListCapacityForMapCells() and the entries (capacity times six bytes from the editor's
     * heap). The base constructor 0x413110 of the original is not called: the bytes it leaves are overwritten here. */
    ToolEntryList6 *Construct();

    /* 0x4126E0 (thiscall, no arguments; ret): the destructor body. Sets the vtable 0x445BF8, frees the entries, then runs the
     * ToolEntryList8 destructor body (0x413140, which sets the vtable 0x445BFC). */
    void Release();

    /* 0x412850 (thiscall, one stack argument value; ret 4; returns the count in eax): removes every record with that value
     * (RemoveEntry with mode 0), starting the scan again after each removal. */
    int32_t RemoveEntriesWithValue(int32_t value);

    /* 0x4128D0 (thiscall, three stack arguments x, y, mode; ret 0xC; returns 1 when a record was removed, else 0). The record
     * with that x and y is removed when mode is 1 and its kind is 0xC9 to 0xCB, mode 2 and its kind is 0xCC, mode 0xFF always,
     * and otherwise when its kind is neither 0xCC nor 0xC9 to 0xCB. A removal records two undo steps, clears the cell's
     * flag 0x04 and the cell word, moves the last record into the gap (memmove of the records after it) and lowers the count. */
    int32_t RemoveEntry(int32_t x, int32_t y, int32_t mode);

    /* 0x412F80 (thiscall, no arguments; ret; returns the count in eax): removes each record whose value differs from the kind
     * of its cell (byte 1 of the cell info grid) and whose kind is not skipped; the kinds 0x1D to 0x3F are skipped except
     * 0x38 to 0x3B (the jump table of the original). The scan restarts after each removal. */
    int32_t RemoveEntriesOtherThanCellKind();

    /* 0x412700 (thiscall: buffer, file, the chunk header by value; ret 0x20; returns ReadFile's result): reads and
     * unpacks the chunk, takes the entries (at most capacity) and drops those outside the map. */
    int32_t LoadChunk(void *buffer, void *file, const ChunkHeader &header);

    /* 0x4127E0 (thiscall, two stack arguments buffer, file; ret 8; returns 1, or 0 after a failed write, with the file
     * closed): packs the entries into buffer and writes them as a chunk of type 7. */
    int32_t SaveChunk(void *buffer, void *file);

    /* 0x413040 (thiscall, no arguments; ret; returns the loop index): removes the entries whose kind the player slot of
     * their value does not allow, and those on a cell with flags (except kinds 0xC9 to 0xCB). */
    int32_t RemoveUnsupportedEntries();

    /* 0x412A50 (thiscall: x, y, kind, value (the player), test only; ret 0x14; returns 1 or 0): adds a record when
     * the player's slot type and the cells around x, y allow the kind */
    int32_t Add(int32_t x, int32_t y, int32_t kind, int32_t value, int32_t testOnly);

private:
    /* public for the offset checks below */
public:
    uint32_t vtableAddress; /* +0 */
    int32_t count;          /* +4 */
    int32_t capacity;       /* +8 */
    uint32_t unknownC;      /* +0xC */
    ToolEntry6 *entries;    /* +0x10 */
};

static_assert(offsetof(ToolEntryList6, count) == 0x4, "ToolEntryList6::count");
static_assert(offsetof(ToolEntryList6, capacity) == 0x8, "ToolEntryList6::capacity");
static_assert(offsetof(ToolEntryList6, entries) == 0x10, "ToolEntryList6::entries");

bool CC_THISCALL S4R_ToolEntryList6_HasKindFrom3DTo41(ToolEntryList6 *self);                  /* 0x4128A0 */
int32_t CC_THISCALL S4R_ToolEntryList6_WriteEntriesToCellGrids(ToolEntryList6 *self);         /* 0x412EB0 */
int32_t CC_THISCALL S4R_ToolEntryList6_HasValue(ToolEntryList6 *self, int32_t value);         /* 0x412F30 */
ToolEntryList6 *CC_THISCALL S4R_ToolEntryList6_Construct(ToolEntryList6 *self);                /* 0x412670 */
void CC_THISCALL S4R_ToolEntryList6_Release(ToolEntryList6 *self);                             /* 0x4126E0 */
int32_t CC_THISCALL S4R_ToolEntryList6_RemoveEntriesWithValue(ToolEntryList6 *self, int32_t value); /* 0x412850 */
int32_t CC_THISCALL S4R_ToolEntryList6_RemoveEntry(ToolEntryList6 *self, int32_t x, int32_t y, int32_t mode); /* 0x4128D0 */
int32_t CC_THISCALL S4R_ToolEntryList6_RemoveEntriesOtherThanCellKind(ToolEntryList6 *self); /* 0x412F80 */
int32_t CC_THISCALL S4R_ToolEntryList6_LoadChunk(ToolEntryList6 *self, void *buffer, void *file, ChunkHeader header); /* 0x412700 */
int32_t CC_THISCALL S4R_ToolEntryList6_SaveChunk(ToolEntryList6 *self, void *buffer, void *file); /* 0x4127E0 */
int32_t CC_THISCALL S4R_ToolEntryList6_RemoveUnsupportedEntries(ToolEntryList6 *self); /* 0x413040 */
int32_t CC_THISCALL S4R_ToolEntryList6_Add(ToolEntryList6 *self, int32_t x, int32_t y, int32_t kind, int32_t value,
                                           int32_t testOnly); /* 0x412A50 */

} // namespace tools
} // namespace editor

#endif

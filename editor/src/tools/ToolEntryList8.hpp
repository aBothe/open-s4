/* ToolEntryList8.hpp - a list of ToolEntry8 records (guess: the cells the tools marked). Layout: the vptr at +0 (the
 * original's vtable 0x445BFC; the constructor sets it), the count at +4, a capacity at +8, unknownC at +0xC and the entries
 * at +0x10. Nothing after +0x14 is known. ToolStackList derives from this class; its vtable (0x445BF4 in the original)
 * overrides slot 0. The ported members stay on this object and the globals of ToolGlobals.hpp. */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"
#include "tools/ChunkHeader.hpp"
#include "tools/ToolEntry8.hpp"

namespace editor {
namespace tools {

class ToolEntryList8 {
public:
    /* 0x413110 (thiscall, no arguments; ret; returns this in eax; the thunk S4R_ToolEntryList8_Construct places the object):
     * count 0, unknownC 0 and the capacity of EntryListCapacityForMapCells(). The entries pointer is not set here. */
    ToolEntryList8();

    /* Slot 0 of the original's vtable 0x445BFC, which is 0x413260 (MapObjectCells::StampObjectCells, cdecl, no arguments:
     * it writes the object cells of the whole map). Thiscall here; returns 0 (the callers of ResetAll do not read eax). */
    virtual int32_t RefreshCellGrids();

    /* 0x412090 (thiscall, two stack arguments x, y; ret 8; returns the index in eax, or -1 when no record has x and y). */
    int32_t FindIndex(int32_t x, int32_t y);

    /* 0x412060 (thiscall, no arguments; ret; returns al): true when a record has a kind from 0x26 to 0x2A (the range is
     * kept as the original has it; its meaning is not known). */
    bool HasKindFrom26To2A();

    /* 0x412350 (thiscall, two stack arguments x, y; ret 8; returns the value of the record, or -1 when there is none). */
    int32_t ValueAt(int32_t x, int32_t y);

    /* 0x412380 (thiscall, two stack arguments x, y; ret 8; returns the kind of the record, or -1 when there is none). */
    int32_t KindAt(int32_t x, int32_t y);

    /* 0x412600 (thiscall, two stack arguments cellInfoByte1, entryKind; ret 8; returns the sum of the values of the records
     * with that kind whose cell has that byte 1 in the cell info grid). */
    int32_t SumValuesMatching(int32_t cellInfoByte1, int32_t entryKind);

    /* 0x413150 (thiscall, no arguments; ret; returns the cell count when it is positive, else 0): clears bit 0x02 of the
     * flags of every cell and sets the count to 0. */
    int32_t ClearEntries();

    /* 0x4133E0 (thiscall, no arguments; ret; returns what RefreshCellGrids returns): clears the first dword of the
     * minimap words and of the cell words, calls ClearEntries, then calls RefreshCellGrids of this object. */
    int32_t ResetAll();

    /* 0x412220 (thiscall, two stack arguments x, y; ret 8; returns the new value, or -1 when there is no record): gives the
     * record a random value from 1 to 8 (RandomBelow(8) plus one), after an undo step of the old value. */
    int32_t RandomizeValueAt(int32_t x, int32_t y);

    /* 0x4122B0 (thiscall, three stack arguments x, y, value; ret 0xC; the callers do not read eax): sets the value of the record
     * at x and y with an undo step. It does nothing when no record has x and y, or when the record's unknown6 is nonzero and
     * value is 0. */
    void SetValueAt(int32_t x, int32_t y, int32_t value);

    /* 0x4123B0 (thiscall, three stack arguments x, y, kind; ret 0xC; returns the index, or -1 when no record has x and y):
     * sets the record's kind and the cell word as (word and 0xF000) + (kind + (word and 0xF00)) (guess: the kind is added
     * into the cell word, which the original does and this comment does not explain). */
    int32_t SetKindAt(int32_t x, int32_t y, int32_t kind);

    /* 0x4120E0 (thiscall, two stack arguments x, y; ret 8; returns the new value, or -1 when there is no record): records an
     * undo step (key y << 16 + x, tag 0xB, old value), lowers the value by one but not below 1, and writes it to the record
     * and to the high byte of the cell word. */
    int32_t DecrementValueAt(int32_t x, int32_t y);

    /* 0x412180 (thiscall, two stack arguments x, y; ret 8; returns the new value, or -1 when there is no record): as
     * DecrementValueAt, but the value rises by one and is kept at most 8. */
    int32_t IncrementValueAt(int32_t x, int32_t y);

    /* 0x412410 (thiscall: buffer, file, the chunk header by value; ret 0x20; returns ReadFile's result): reads and
     * unpacks the chunk and takes the entries, at most capacity. */
    int32_t LoadChunk(void *buffer, void *file, const ChunkHeader &header);

    /* 0x412480 (thiscall, two stack arguments buffer, file; ret 8; returns 1, or 0 after a failed write, with the file
     * closed): packs the entries into buffer and writes them as a chunk of type 9. */
    int32_t SaveChunk(void *buffer, void *file);

    /* 0x4124F0 (thiscall, no arguments; ret; returns the count in eax): for each entry and each of 7 neighbourhood cells
     * on the map, sets flag 8 of the neighbour and writes ((value + 0xF) << 8) + kind into the entry's cell word. It is
     * slot 0 (RefreshCellGrids) of ToolStackList, which calls it. */
    int32_t MarkEntryCells();

    /* 0x411B80 (thiscall, no arguments; ret): the destructor body of ToolStackList (guess): frees the entries. */
    void ReleaseDerived();

    /* 0x411BA0 (thiscall: x, y, kind, value, keep always, test only; ret 0x18; returns 1 or 0): adds a record, or
     * changes the kind of the one at x, y. Keep always adds it on a blocked cell too and marks it with unknown6 = 0. */
    int32_t Add(int32_t x, int32_t y, int32_t kind, int32_t value, int32_t keepAlways, int32_t testOnly);

    /* 0x411E90 (thiscall: x, y, force; ret 0xC; returns 1 or 0): removes the record at x, y; a record with unknown6 0
     * only with force */
    int32_t Remove(int32_t x, int32_t y, int32_t force);

private:
    /* writes the new value into the record and the cell word of (x, y); no undo step (the callers record it) */
    void StoreValueAt(int32_t index, int32_t x, int32_t y, int32_t newValue);

    /* public for the offset checks below */
public:
    int32_t count;          /* +4 (after the vptr at +0) */
    int32_t capacity;       /* +8 */
    uint32_t unknownC;      /* +0xC */
    ToolEntry8 *entries;    /* +0x10 */
};

static_assert(offsetof(ToolEntryList8, count) == 0x4, "ToolEntryList8::count");
static_assert(offsetof(ToolEntryList8, capacity) == 0x8, "ToolEntryList8::capacity");
static_assert(offsetof(ToolEntryList8, entries) == 0x10, "ToolEntryList8::entries");

/* hook entries of the members above (thiscall; the object is the first argument) */
int32_t CC_THISCALL S4R_ToolEntryList8_FindIndex(ToolEntryList8 *self, int32_t x, int32_t y);      /* 0x412090 */
bool CC_THISCALL S4R_ToolEntryList8_HasKindFrom26To2A(ToolEntryList8 *self);                       /* 0x412060 */
int32_t CC_THISCALL S4R_ToolEntryList8_ValueAt(ToolEntryList8 *self, int32_t x, int32_t y);       /* 0x412350 */
int32_t CC_THISCALL S4R_ToolEntryList8_KindAt(ToolEntryList8 *self, int32_t x, int32_t y);        /* 0x412380 */
int32_t CC_THISCALL S4R_ToolEntryList8_SumValuesMatching(ToolEntryList8 *self, int32_t entryKind,
                                                         int32_t cellInfoByte1);                   /* 0x412600 */
int32_t CC_THISCALL S4R_ToolEntryList8_ClearEntries(ToolEntryList8 *self);                         /* 0x413150 */
int32_t CC_THISCALL S4R_ToolEntryList8_ResetAll(ToolEntryList8 *self);                             /* 0x4133E0 */
int32_t CC_THISCALL S4R_ToolEntryList8_DecrementValueAt(ToolEntryList8 *self, int32_t x, int32_t y); /* 0x4120E0 */
int32_t CC_THISCALL S4R_ToolEntryList8_IncrementValueAt(ToolEntryList8 *self, int32_t x, int32_t y); /* 0x412180 */
ToolEntryList8 *CC_THISCALL S4R_ToolEntryList8_Construct(ToolEntryList8 *self);                    /* 0x413110 */
int32_t CC_THISCALL S4R_ToolEntryList8_RandomizeValueAt(ToolEntryList8 *self, int32_t x, int32_t y); /* 0x412220 */
void CC_THISCALL S4R_ToolEntryList8_SetValueAt(ToolEntryList8 *self, int32_t x, int32_t y, int32_t value); /* 0x4122B0 */
int32_t CC_THISCALL S4R_ToolEntryList8_SetKindAt(ToolEntryList8 *self, int32_t x, int32_t y, int32_t kind); /* 0x4123B0 */
int32_t CC_THISCALL S4R_ToolEntryList8_LoadChunk(ToolEntryList8 *self, void *buffer, void *file, ChunkHeader header); /* 0x412410 */
int32_t CC_THISCALL S4R_ToolEntryList8_SaveChunk(ToolEntryList8 *self, void *buffer, void *file); /* 0x412480 */
int32_t CC_THISCALL S4R_ToolEntryList8_MarkEntryCells(ToolEntryList8 *self);                      /* 0x4124F0 */
void CC_THISCALL S4R_ToolEntryList8_ReleaseDerived(ToolEntryList8 *self); /* 0x411B80 */
int32_t CC_THISCALL S4R_ToolEntryList8_Add(ToolEntryList8 *self, int32_t x, int32_t y, int32_t kind, int32_t value,
                                           int32_t keepAlways, int32_t testOnly); /* 0x411BA0 */
int32_t CC_THISCALL S4R_ToolEntryList8_Remove(ToolEntryList8 *self, int32_t x, int32_t y, int32_t force); /* 0x411E90 */

} // namespace tools
} // namespace editor

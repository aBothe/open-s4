/* ToolStackList.hpp - a list of ToolEntry8 records for the stacks of the map (guess: the stack list of the map grids, see
 * MapGrids.cpp). It derives from ToolEntryList8 (the original's vtable 0x445BF4 is a derived class's vtable): slot 0
 * (RefreshCellGrids) is overridden, and slots 1 and 2 follow. Nothing after +0x14 is known. */
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"
#include "tools/ToolEntryList8.hpp"

namespace editor {
namespace tools {

class ToolStackList final : public ToolEntryList8 {
public:
    /* 0x411B10 (thiscall, no arguments; ret; returns this in eax; the thunk S4R_ToolStackList_Construct places the object):
     * the ToolEntryList8 constructor (0x413110) runs first, then the capacity of ((MapWidth squared rounded down to a
     * multiple of eight, see StackListCapacityForMapCells) divided by eight, plus one) and the entries (capacity times eight
     * bytes from the editor's heap). The original's SEH frame only runs the ToolEntryList8 destructor body (0x413140) when
     * the constructor unwinds, which the malloc of the heap never does: it is not reproduced. */
    ToolStackList();

    /* Slot 0 of the vtable 0x445BF4, overriding ToolEntryList8::RefreshCellGrids: calls MarkEntryCells (0x4124F0). */
    int32_t RefreshCellGrids() override;

    /* Slot 1 of the vtable 0x445BF4 (0x412EB0): the original reads the eight-byte records with a stride of six bytes (its
     * loop adds six). Kept as it is; nothing calls this slot. Returns the count. */
    virtual int32_t WriteEntriesToCellGrids();

    /* Slot 2 of the vtable 0x445BF4 (0x413260): the object cells of the whole map, as ToolEntryList8::RefreshCellGrids. */
    virtual int32_t StampMapObjectCells();
};

static_assert(offsetof(ToolStackList, count) == 0x4, "ToolStackList::count");
static_assert(offsetof(ToolStackList, capacity) == 0x8, "ToolStackList::capacity");
static_assert(offsetof(ToolStackList, entries) == 0x10, "ToolStackList::entries");

/* hook entry of the constructor above (thiscall; the object is the first argument) */
ToolStackList *CC_THISCALL S4R_ToolStackList_Construct(ToolStackList *self); /* 0x411B10 */

} // namespace tools
} // namespace editor

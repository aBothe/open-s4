/* ToolStackList.cpp - the constructor of ToolStackList (0x411B10, thiscall, no arguments; ret; returns this in eax) and its
 * virtual slots 0 to 2 (0x4124F0, 0x412EB0, 0x413260). */
#include <string.h>

#include "tools/ToolStackList.hpp"

#include "tools/ToolEntryList6.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace tools {

namespace {

/* the capacity of the stack list: MapWidth squared, rounded down to a multiple of eight by the signed shift (the sign fix-up
 * is the mask 7 for a negative value), divided by eight, plus one. The listing is cdq; and edx, 7; add; sar 3; inc. */
int32_t StackListCapacityForMapCells() {
    uint32_t squareBits = uint32_t(MapWidthGlobal()) * uint32_t(MapWidthGlobal());
    int32_t square = int32_t(squareBits);
    return ((square + ((square >> 31) & 7)) >> 3) + 1;
}

} // namespace

/* 0x411B10: the entries are 8 bytes each (shl eax, 3 before the allocation) and the allocation is the editor's heap. */
ToolStackList::ToolStackList() {
    capacity = StackListCapacityForMapCells();
    entries = static_cast<ToolEntry8 *>(AllocateEntryBytes(uint32_t(capacity) * sizeof(ToolEntry8)));
    /* not in the original: a new entry leaves byte 7 (unknown7) as the memory had it and the map is saved with it; the
     * original's memory has zeros there */
    if (entries != nullptr)
        memset(entries, 0, uint32_t(capacity) * sizeof(ToolEntry8));
}

/* 0x4124F0 (slot 0 of the vtable 0x445BF4) */
int32_t ToolStackList::RefreshCellGrids() { return MarkEntryCells(); }

/* 0x412EB0 (slot 1 of the vtable 0x445BF4): the six-byte stride over the eight-byte records, as in the original */
int32_t ToolStackList::WriteEntriesToCellGrids() {
    return ToolEntryList6::WriteRecordsToCellGrids(reinterpret_cast<const ToolEntry6 *>(entries), count);
}

/* 0x413260 (slot 2 of the vtable 0x445BF4): the same code as the slot 0 of ToolEntryList8 */
int32_t ToolStackList::StampMapObjectCells() { return ToolEntryList8::RefreshCellGrids(); }

ToolStackList *CC_THISCALL S4R_ToolStackList_Construct(ToolStackList *self) { return new (self) ToolStackList(); }

} // namespace tools
} // namespace editor

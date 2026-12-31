/* ToolStackList.hpp - a list of ToolEntry8 records for the stacks of the map (guess: the stack list of the map grids, see
 * MapGrids.cpp). Same layout as ToolEntryList8: the vtable at +0 (here 0x445BF4, the derived class's vtable of the original),
 * the count at +4, a capacity at +8, unknownC at +0xC and the entries at +0x10. Nothing after +0x14 is known. */
#ifndef EDITOR_TOOLS_TOOLSTACKLIST_HPP
#define EDITOR_TOOLS_TOOLSTACKLIST_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"
#include "tools/ToolEntry8.hpp"

namespace editor {
namespace tools {

class ToolStackList {
public:
    /* 0x411B10 (thiscall, no arguments; ret; returns this in eax): the constructor of the stack list. The original first runs
     * the ToolEntryList8 constructor (0x413110) and then sets the vtable 0x445BF4, unknownC 0, count 0, a capacity of
     * ((MapWidth squared rounded down to a multiple of eight, see EntryListCapacityForMapCells) divided by eight, plus one)
     * and the entries (capacity times eight bytes from the editor's heap). The bytes that 0x413110 leaves are overwritten
     * here, so they are not written first. The original's SEH frame only runs the ToolEntryList8 destructor body (0x413140)
     * when the constructor unwinds, which the malloc of the heap never does: it is not reproduced. */
    ToolStackList *Construct();

    uint32_t vtableAddress; /* +0 */
    int32_t count;          /* +4 */
    int32_t capacity;       /* +8 */
    uint32_t unknownC;      /* +0xC */
    ToolEntry8 *entries;    /* +0x10 */
};

static_assert(offsetof(ToolStackList, count) == 0x4, "ToolStackList::count");
static_assert(offsetof(ToolStackList, capacity) == 0x8, "ToolStackList::capacity");
static_assert(offsetof(ToolStackList, entries) == 0x10, "ToolStackList::entries");

/* hook entry of the constructor above (thiscall; the object is the first argument) */
ToolStackList *CC_THISCALL S4R_ToolStackList_Construct(ToolStackList *self); /* 0x411B10 */

} // namespace tools
} // namespace editor

#endif

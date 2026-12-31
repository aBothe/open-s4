/* ToolEntryList6.hpp - a list of ToolEntry6 records (guess: the cells of a second tool layer). Layout as ToolEntryList8:
 * the vtable 0x445BF8 at +0 (set by the constructor 0x412670), the count at +4, a capacity at +8 and the entries at +0x10.
 * Nothing after +0x14 is known. */
#ifndef EDITOR_TOOLS_TOOLENTRYLIST6_HPP
#define EDITOR_TOOLS_TOOLENTRYLIST6_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"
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

} // namespace tools
} // namespace editor

#endif

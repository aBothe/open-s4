/* game/states/StatDetailEntry.hpp - one entry of the details table of the end statistic (dialog 0x15) of S4_Main.exe.
 * The table is at 0xA0AD78: 100 entries of 0x24 bytes, built by the static initializer 0x535A00. The element constructor
 * is 0x535A60 (it zeroes both strings and sets the allocator byte of the first from its argument) and the destructor is
 * 0x535A90 (it releases the second string's buffer); neither is rebuilt. The entry after the last one is the scroll
 * position of the details list (0xA0BB88, CStateEndStatistic::DetailScroll). */
#ifndef S4R_STATDETAILENTRY_HPP
#define S4R_STATDETAILENTRY_HPP

#include "msvc6_string.h"

namespace game::states::menus {

struct StatDetailEntry {
    msvc6::MsvcString first;  /* +0x00: the first text of the row: the buffer pointer is shown, or the empty text when null */
    msvc6::MsvcString second; /* +0x10: the second text of the row, the same way */
    int32_t font;             /* +0x20: the font template of the row (given to SetFontTemplate) */

    /* the table itself (100 entries; index = absolute row index, the scroll position is the first index shown) */
    static StatDetailEntry *Table() { return reinterpret_cast<StatDetailEntry *>(static_cast<uintptr_t>(0x00A0AD78u)); }
};

static_assert(sizeof(StatDetailEntry) == 0x24, "details entry is 0x24 bytes");
static_assert(offsetof(StatDetailEntry, first) == 0x00, "details entry: first");
static_assert(offsetof(StatDetailEntry, second) == 0x10, "details entry: second");
static_assert(offsetof(StatDetailEntry, font) == 0x20, "details entry: font");

} /* namespace game::states::menus */

#endif

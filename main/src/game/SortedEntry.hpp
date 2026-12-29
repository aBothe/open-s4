/* game/SortedEntry.hpp - the element of the lists that the function at 0x57D810 sorts (its class is not known; the name is a guess
   from the sort). Namespace game. */
#ifndef S4R_SORTEDENTRY_HPP
#define S4R_SORTEDENTRY_HPP

#include <stdint.h>

namespace game {

struct SortedEntry {
    void  **vtable;       /* +0x00: slot 2 is the destructor the list runs */
    uint8_t pad04[0x10];
    uint8_t sortKey;      /* +0x14 */
    uint8_t pad15[0x0B];
};
static_assert(sizeof(SortedEntry) == 0x20, "SortedEntry: the list nodes are 0x28 bytes");

} /* namespace game */

#endif

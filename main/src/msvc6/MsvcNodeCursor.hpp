/*
 * A two-field cursor over a linked node list, as the original 0x514FE0 keeps it.
 *
 * Layout (8 bytes):
 *   +0x00: node, the current node (null when the walk is done)
 *   +0x04: next, the node after it (node->next at node +0x24)
 * A node holds a signed count at +0x0C and the link to the next node at +0x24.
 *
 * Guess: no game class owns this cursor yet, so the name is the library's.
 */
#ifndef S4R_MSVC6_MSVCNODECURSOR_HPP
#define S4R_MSVC6_MSVCNODECURSOR_HPP

#include "msvc6.h"

namespace msvc6 {

struct MsvcNodeCursor {
    void *node; /* +0x00 */
    void *next; /* +0x04 */

    /* 0x514FE0 (thiscall, no arguments; ret 0): walks from next to the first node whose count (+0x0C) is positive,
     * sets node to it and next to its successor, and returns true. Otherwise sets both to null and returns false. */
    bool SeekNonEmpty();
};

static_assert(offsetof(MsvcNodeCursor, node) == 0x00, "node");
static_assert(offsetof(MsvcNodeCursor, next) == 0x04, "next");
static_assert(sizeof(MsvcNodeCursor) == 0x08, "size of the cursor");

/* the thunk of 0x514FE0: returns the bool in al */
bool CC_THISCALL S4R_MsvcNodeCursor_SeekNonEmpty(MsvcNodeCursor *self);

} /* namespace msvc6 */

#endif

/*
 * MSVC6 std::list node (MSVCP60 _Node), as the original 0x4474D0 builds it.
 *
 * Layout (the original writes the first 8 bytes; the node is 0x20 bytes in all):
 *   +0x00: prev link
 *   +0x04: next link
 * The remaining 0x18 bytes are not set by the constructor.
 *
 * Guess: this is the list node constructor behind _Buynode in VC6's std::list, named after
 * its use. The original takes two stack arguments: the first becomes prev, the second next.
 */
#ifndef S4R_MSVC6_MSVCLISTNODE_HPP
#define S4R_MSVC6_MSVCLISTNODE_HPP

#include "msvc6.h"

namespace msvc6 {

struct MsvcListNode {
    MsvcListNode *prev; /* +0x00 */
    MsvcListNode *next; /* +0x04 */
};

static_assert(offsetof(MsvcListNode, prev) == 0x00, "prev");
static_assert(offsetof(MsvcListNode, next) == 0x04, "next");
static_assert(sizeof(MsvcListNode) == 0x08, "size of the linked fields");

/* 0x4474D0, stdcall (ret 8): allocates a 0x20-byte node; prev and next are the two arguments,
 * each replaced by the node itself when NULL. */
MsvcListNode *CC_STDCALL S4R_MsvcListNode_Construct(MsvcListNode *prev, MsvcListNode *next);

} /* namespace msvc6 */

#endif

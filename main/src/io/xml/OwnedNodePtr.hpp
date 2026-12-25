/*
 * OwnedNodePtr: the auto_ptr-like local of the XML readers (guess; the owner class is not known). The original keeps two
 * dwords in the frame: a flag byte and a node pointer, and its unwind actions (the funclets 0x58DEE0, 0x58DF00 and 0x58DF20)
 * delete the node when the flag is set.
 *
 *   +0x00: owns, a byte (non-zero: the destructor deletes the node)
 *   +0x04: node, the object pointer (the XML node; its slot 0 is the deleting destructor, called with flag 1)
 *
 * Set takes the result of a reader call: owns = (node != 0). Release clears the flag (the node is handed to the owner list).
 */
#ifndef S4R_IO_XML_OWNEDNODEPTR_HPP
#define S4R_IO_XML_OWNEDNODEPTR_HPP

#include "msvc6.h"

namespace io {
namespace xml {

struct OwnedNodePtr {
    uint8_t owns;   /* +0x00 */
    void *node;     /* +0x04 */

    OwnedNodePtr() : owns(0), node(nullptr) {}

    /* the node returned by a reader call (owns = node != 0, as the original's setne) */
    void Set(void *value)
    {
        node = value;
        owns = (value != nullptr) ? 1 : 0;
    }

    /* the owner list takes the node over */
    void Release()
    {
        owns = 0;
    }

    /* the destructor of the original's funclets: when owned and not null, the node's slot 0 is called with flag 1 */
    ~OwnedNodePtr()
    {
        if (owns != 0 && node != nullptr) {
            typedef void(CC_THISCALL * DeleteFn)(void *, uint32_t);
            reinterpret_cast<DeleteFn>(VFUNC(node, 0))(node, 1u);
        }
    }

    OwnedNodePtr(const OwnedNodePtr &) = delete;
    OwnedNodePtr &operator=(const OwnedNodePtr &) = delete;
};

static_assert(offsetof(OwnedNodePtr, owns) == 0x00, "owns");
static_assert(offsetof(OwnedNodePtr, node) == 0x04, "node");

} // namespace xml
} // namespace io

#endif

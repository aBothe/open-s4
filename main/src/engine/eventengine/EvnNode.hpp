/*
 * EvnNode.hpp - one node of the handle ring of EventEngine.dll (engine::eventengine::EvnNode). 0xC bytes, from operator new
 * (0x18401BDC). Name is a guess: the node of the list of registered handles.
 */
#ifndef S4R_EVENTENGINE_EVNNODE_HPP
#define S4R_EVENTENGINE_EVNNODE_HPP

#include <stddef.h>

namespace engine {
namespace eventengine {

struct EvnNode {
    EvnNode *next;   /* +0 */
    EvnNode *prev;   /* +4 */
    void    *handle; /* +8: the registered handle, the value copied from *value by Insert */
};

static_assert(offsetof(EvnNode, prev) == 0x04, "EvnNode::prev");
static_assert(offsetof(EvnNode, handle) == 0x08, "EvnNode::handle");

} // namespace eventengine
} // namespace engine

#endif

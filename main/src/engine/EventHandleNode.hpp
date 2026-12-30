/* engine/EventHandleNode.hpp - one node of the ring of registered event handles (EventEngine.dll). 0xC bytes. */
#ifndef S4R_EVENTHANDLENODE_HPP
#define S4R_EVENTHANDLENODE_HPP

namespace engine {

struct EventHandleNode {
    EventHandleNode *next;
    EventHandleNode *previous;
    void            *handle; /* an object whose vtable slot 0 receives events: bool (__stdcall *)(handle, event) */
};

static_assert(sizeof(EventHandleNode) == 0xC, "EventHandleNode size");

} // namespace engine

#endif

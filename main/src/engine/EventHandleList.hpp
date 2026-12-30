/*
 * engine/EventHandleList.hpp - the registered event handles of the event engine (EventEngine.dll): a ring with a sentinel
 * node, newest handle first. The nodes come from the C runtime heap. IEventEngine::SendAMessage walks the ring itself, as a
 * handler may register or unregister handles while it runs.
 */
#ifndef S4R_EVENTHANDLELIST_HPP
#define S4R_EVENTHANDLELIST_HPP

#include "engine/EventHandleNode.hpp"

namespace engine {

class EventHandleList {
public:
    EventHandleList();  /* 0x18401C00 */
    ~EventHandleList(); /* 0x18401CB5: frees the nodes and the sentinel */
    void InsertFirst(void *handle); /* 0x18401674, at sentinel->next */
    void Erase(const void *handle); /* 0x184016AC: removes every node with the handle */
    bool Contains(const void *handle) const;

    EventHandleNode *sentinel;
    unsigned         count;
};

} // namespace engine

#endif

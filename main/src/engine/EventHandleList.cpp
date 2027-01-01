/* engine/EventHandleList.cpp - see EventHandleList.hpp */
#include "msvc6.h"
#include "engine/EventHandleList.hpp"
#include "msvc6_runtime.hpp"

namespace engine {
namespace {

EventHandleNode *NewNode()
{
    return static_cast<EventHandleNode *>(msvc6::OperatorNew(sizeof(EventHandleNode)));
}

} // namespace

EventHandleList::EventHandleList() : sentinel(NewNode()), count(0)
{
    sentinel->next     = sentinel;
    sentinel->previous = sentinel;
}

EventHandleList::~EventHandleList()
{
    EventHandleNode *node = sentinel->next;
    while (node != sentinel) {
        EventHandleNode *const next = node->next;
        msvc6::OperatorDelete(node);
        node = next;
    }
    msvc6::OperatorDelete(sentinel);
}

void EventHandleList::InsertFirst(void *handle)
{
    EventHandleNode *const position = sentinel->next;
    EventHandleNode *const node     = NewNode();
    node->next           = position;
    node->previous       = position->previous;
    position->previous   = node;
    node->previous->next = node;
    node->handle         = handle;
    ++count;
}

void EventHandleList::Erase(const void *handle)
{
    EventHandleNode *node = sentinel->next;
    while (node != sentinel) {
        EventHandleNode *const next = node->next;
        if (node->handle == handle) {
            node->previous->next = node->next;
            node->next->previous = node->previous;
            msvc6::OperatorDelete(node);
            --count;
        }
        node = next;
    }
}

bool EventHandleList::Contains(const void *handle) const
{
    for (const EventHandleNode *node = sentinel->next; node != sentinel; node = node->next)
        if (node->handle == handle)
            return true;
    return false;
}

} // namespace engine

/*
 * EvnHandleList.cpp - the handle list of EventEngine.dll (engine::eventengine::EvnHandleList): construction, node allocation,
 * insert, erase and free. Each member is the port of one function of the listing. The hook thunks are in EventEngineHooks.cpp.
 */
#include "engine/eventengine/EvnHandleList.hpp"

#define EVN_VT_HANDLELIST 0x184030E4u /* EvnHandleList vtable */

namespace engine {
namespace eventengine {

/* 0x18401BDC: operator new(0xC) through the DLL's IAT slot 0x18403038 (the original's 0x18401FA6 jump) */
EvnNode *EvnHandleList::NewNode(EvnNode *next, EvnNode *prev)
{
    EvnNode *node = static_cast<EvnNode *>(((void *(CC_CDECL *)(unsigned))IAT_PTR(0x18403038))(sizeof(EvnNode)));
    node->next = next ? next : node;
    node->prev = prev ? prev : node;
    return node; /* handle is not written here: Insert sets it */
}

/* 0x18401F18: free through the CRT at 0x18402222 */
void EvnHandleList::FreeNode(EvnNode *node)
{
    ((void (CC_CDECL *)(void *))0x18402222)(node);
}

/* 0x18401C00: the flag is the top byte of this (the original reads it from the pushed ECX), sentinel = a closed node, count = 0 */
EvnHandleList *EvnHandleList::Construct()
{
    flag     = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 24);
    sentinel = NewNode(nullptr, nullptr);
    count    = 0;
    vtable   = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_HANDLELIST));
    return this;
}

/* 0x18401674: inserts a node with *value before position (the original's NewNode(position, position->prev)) */
EvnNode **EvnHandleList::Insert(EvnNode **out, EvnNode *position, void *const *value)
{
    EvnNode *node = NewNode(position, position->prev);
    position->prev = node;
    node->prev->next = node;
    node->handle = *value;
    count++;
    *out = node;
    return out;
}

/* 0x184016AC: walks the ring from the sentinel; every node whose handle equals *value is unlinked and freed */
void EvnHandleList::Erase(void *const *value)
{
    EvnNode *end  = sentinel;
    EvnNode *node = end->next;
    while (node != end) {
        if (node->handle == *value) {
            EvnNode *victim = node;
            node = node->next;
            victim->prev->next = victim->next;
            victim->next->prev = victim->prev;
            FreeNode(victim);
            count--;
        } else {
            node = node->next;
        }
    }
}

} // namespace eventengine
} // namespace engine

/*
 * EvnHandleList.cpp - the handle list of EventEngine.dll (engine::eventengine::EvnHandleList): construction, node allocation,
 * insert, erase and free. Each member is the port of one function of the listing. The hook thunks are in EventEngineHooks.cpp.
 */
#include "msvc6.h"
#include "engine/eventengine/EvnHandleList.hpp"
#include "UnwindGuard.hpp"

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

/* 0x18401D38: the nodes from first up to last (exclusive) are unlinked and freed, count is decremented for each; *out = last. */
void EvnHandleList::EraseRange(EvnNode **out, EvnNode *first, EvnNode *last)
{
    while (first != last) {
        EvnNode *next = first->next;
        first->prev->next = first->next;
        first->next->prev = first->prev;
        FreeNode(first);
        count--;
        first = next;
    }
    *out = first;
}

/* 0x18401CB5: the ring is emptied (EraseRange from the first node to the sentinel), the sentinel node is freed, sentinel = null, count = 0.
 * The local out of the listing's EraseRange call is not used afterwards. */
void EvnHandleList::ClearRing()
{
    EvnNode *end = sentinel;
    EvnNode *local = nullptr;
    EraseRange(&local, end->next, end);
    FreeNode(end);
    sentinel = nullptr;
    count = 0;
}

/* 0x18401C48 (thiscall, plain ret). Listing: FuncInfo 0x18403390, handler 0x1840229C, one unwind action (state 0 -> -1, 0x18402288):
 * ClearRing on this (ecx = this + 4 when this is not null). The body: [this] = 0x184030E4; state 0: while count != 0 { value = the
 * handle of sentinel->next; Erase(&value); FreeNode(value) } (the listing calls the same CRT free as FreeNode for the handle);
 * state -1: ClearRing. */
void EvnHandleList::Destruct()
{
    vtable = reinterpret_cast<void *>(static_cast<uintptr_t>(EVN_VT_HANDLELIST));
    msvc6::UnwindGuard onExit([&] { ClearRing(); });
    while (count != 0) {
        void *value = sentinel->next->handle;
        Erase(&value);
        FreeNode(static_cast<EvnNode *>(value));
    }
}

} // namespace eventengine
} // namespace engine

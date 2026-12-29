/*
 * EvnHandleList.hpp - engine::eventengine::EvnHandleList (EventEngine.dll). GUESS of the name: the list of registered handles of
 * RebuiltEventEngine, a ring with a sentinel node. Layout: vtable 0x184030E4 at +0, flag byte at +4 (the top byte of the object's address,
 * set by Construct), sentinel node at +8, element count at +0xC.
 *
 * The ring operations Insert and Erase run on the ring at +4 in the original (the callers pass this+4 as ECX: the flag, sentinel and
 * count are then at ring+0, +4 and +8). FromRing() converts that pointer, so the hook thunks can pass the original's argument on.
 */
#ifndef S4R_EVENTENGINE_EVNHANDLELIST_HPP
#define S4R_EVENTENGINE_EVNHANDLELIST_HPP

#include <stdint.h>
#include <stddef.h>
#include "engine/eventengine/EvnNode.hpp"

namespace engine {
namespace eventengine {

class EvnHandleList {
public:
    void     *vtable;    /* +0x00: 0x184030E4 */
    uint8_t   flag;      /* +0x04: set by Construct from the top byte of the object's address */
    EvnNode  *sentinel;  /* +0x08 */
    unsigned  count;     /* +0x0C */

    /* the list object for a ring pointer as the original passes it (ECX of Insert and Erase: this+4) */
    static EvnHandleList *FromRing(void *ring) { return reinterpret_cast<EvnHandleList *>(static_cast<char *>(ring) - 4); }

    /* 0x18401C00 (thiscall, no stack argument; plain ret): builds an empty list and returns this */
    EvnHandleList *Construct();
    /* 0x18401BDC (stdcall, ret 8): allocates a node; next and prev are the node itself when null */
    static EvnNode *NewNode(EvnNode *next, EvnNode *prev);
    /* 0x18401F18 (cdecl, one argument, ret 0): frees a node through the CRT free at 0x18402222 */
    static void FreeNode(EvnNode *node);
    /* 0x18401674 (thiscall on the ring, ret 0xC): inserts *value before position; *out receives the node, out is returned */
    EvnNode **Insert(EvnNode **out, EvnNode *position, void *const *value);
    /* 0x184016AC (thiscall on the ring, ret 4): removes every node whose handle equals *value */
    void Erase(void *const *value);
    /* 0x18401C48 (thiscall, plain ret): destructor. vtable = 0x184030E4; while count != 0 the handle of the first node is erased
       with all its nodes (Erase) and freed; then ClearRing. The listing's unwind action (state 0 -> -1, 0x18402288) is ClearRing. */
    void Destruct();
    /* 0x18401CB5 (thiscall, plain ret): EraseRange from the first node to the sentinel, the sentinel is freed, sentinel = null, count = 0 */
    void ClearRing();
    /* 0x18401D38 (thiscall on the ring, ret 0xC): unlinks and frees the nodes from first up to last (last is not freed), count--
       for each; *out = last */
    void EraseRange(EvnNode **out, EvnNode *first, EvnNode *last);
};

static_assert(offsetof(EvnHandleList, flag) == 0x04, "EvnHandleList::flag");
static_assert(offsetof(EvnHandleList, sentinel) == 0x08, "EvnHandleList::sentinel");
static_assert(offsetof(EvnHandleList, count) == 0x0C, "EvnHandleList::count");

} // namespace eventengine
} // namespace engine

#endif

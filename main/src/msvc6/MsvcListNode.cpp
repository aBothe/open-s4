/**
 * @file MsvcListNode.cpp
 * @brief msvc6::MsvcListNode (guess: the VC6 std::list node built by _Buynode)
 * @details
 *   `src/msvc6/MsvcListNode.cpp` (with `MsvcListNode.hpp`)
 *   the list node constructor 0x4474D0 (stdcall, ret 8): `operator new` of 0x20 bytes, prev = the first argument, next = the second, each NULL meaning the node itself; hooked. The callers (0x4468FF, 0x44B76F, 0x45B39D, 0x45B454, 0x45C0EE, 0x4730C1, 0x473214, 0x4739F4) stay original. Checked: checkrets 2161 hooks, 0 mismatches; a 10 s direct load of `5-load-settlers` reaches the main loop and exits normally. The first version set both links from the second argument and froze the game in the main loop (fixed).
 */

/*
 * MSVC6 std::list node constructor, original 0x4474D0 (stdcall, ret 8).
 *
 * Original code: node = operator new(0x20);
 *   prev = arg1 (the first stack argument); if prev == NULL: prev = node;  node->prev = prev;
 *   next = arg2 (the second stack argument); if next == NULL: next = node;  node->next = next;
 *   return node;
 * Found by the freeze test: an earlier version used only the second argument for both links.
 */
#include "msvc6/MsvcListNode.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"

namespace msvc6 {

/* the original node size: the linked fields are the first 8 bytes of it */
static constexpr size_t MSVC_LIST_NODE_SIZE = 0x20;

MsvcListNode *CC_STDCALL S4R_MsvcListNode_Construct(MsvcListNode *next, MsvcListNode *prev)
{
    MsvcListNode *node = static_cast<MsvcListNode *>(game_new(MSVC_LIST_NODE_SIZE));
    node->next = next ? next : node;
    node->prev = prev ? prev : node;
    return node;
}

} /* namespace msvc6 */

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
#include "s4.h"

namespace msvc6 {

/* the original node size: the linked fields are the first 8 bytes of it */
static constexpr size_t MSVC_LIST_NODE_SIZE = 0x20;

MsvcListNode *CC_STDCALL S4R_MsvcListNode_Construct(MsvcListNode *prev, MsvcListNode *next)
{
    MsvcListNode *node = static_cast<MsvcListNode *>(game_new(MSVC_LIST_NODE_SIZE));
    node->prev = prev ? prev : node;
    node->next = next ? next : node;
    return node;
}

} /* namespace msvc6 */

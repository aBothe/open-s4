/*
 * EcoListNode_SetNextAndIndex.cpp - EcoListNode::SetNextAndIndex (0x19801F10, see EcoListNode.hpp). The name is a guess from
 * the two stores. The thunk at the bottom keeps the stdcall convention and ret 0xC.
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoListNode.hpp"

namespace engine {
namespace economyai {

/* 0x19801F10 (stdcall, three stack arguments: node, next, index; ret 0xC; eax = node):
 *   mov eax,[esp+4]; mov ecx,[esp+8]; mov edx,[esp+0xC]; [eax+4] = ecx; [eax+8] = edx; ret 0xC */
EcoListNode *EcoListNode::SetNextAndIndex(EcoListNode *node, EcoListNode *next, int32_t index)
{
    node->next = next;
    node->index = index;
    return node;
}

/* ---- thunk: original calling convention and ret N ---- */

EcoListNode *CC_STDCALL S4R_EcoListNode_SetNextAndIndex(EcoListNode *node, EcoListNode *next, int32_t index)
{
    EcoListNode *result = EcoListNode::SetNextAndIndex(node, next, index);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace economyai */
} /* namespace engine */

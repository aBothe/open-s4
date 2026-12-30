/*
 * EcoOwningListNode.cpp - see EcoOwningListNode.hpp. The exception frames of the original constructor and of AppendRecord are
 * not reproduced (they only clean up on an exception).
 */
#include "msvc6.h"
#include "engine/economyai/nodes/EcoOwningListNode.hpp"
#include "engine/economyai/nodes/EcoPartHolderNode.hpp"

namespace engine::economyai {

/* 0x19802A80 */
EcoOwningListNode::EcoOwningListNode()
{
    void *block = operator new(sizeof(EcoNodeList));
    list = block != nullptr ? ::new (block) EcoNodeList() : nullptr;
}

/* 0x19802B10 */
EcoOwningListNode::~EcoOwningListNode()
{
    if (list != nullptr) {
        list->Clear();
        operator delete(list);
    }
}

/* 0x19802B70 (and 0x19802430) */
int32_t EcoOwningListNode::ListCount() const
{
    return list->count;
}

/* 0x19802B80 */
EcoListNode *EcoOwningListNode::FindListNodeByIndex(int32_t index) const
{
    return list->FindByIndex(index);
}

/* 0x19802B90 */
int32_t EcoOwningListNode::AppendListNode(EcoListNode *node)
{
    return list->Append(node);
}

/* 0x19802440 */
int32_t EcoOwningListNode::AppendRecord(uint32_t first, uint32_t second)
{
    void *block = operator new(sizeof(EcoPartHolderNode));
    EcoPartHolderNode *record = nullptr;
    if (block != nullptr)
        record = ::new (block) EcoPartHolderNode(static_cast<int32_t>(first),
                                                 reinterpret_cast<const int32_t *>(static_cast<uintptr_t>(second)));
    return list->Append(record);
}

} /* namespace engine::economyai */
